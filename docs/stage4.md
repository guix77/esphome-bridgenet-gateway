# Stage 4 — generic BridgeNet register decoder

## Scope and implementation

This user-defined stage 4 delivers the generic decoder. It supersedes the older
functional-parity scope proposed for stage 4 in the initial audit; Home Assistant
migration remains future work. Stage 5 has not started and requires a new user
instruction.

The upstream transport remains pinned and unmodified. Version remains 0.1.0.
Active reads remain disabled in configuration and at boot. No Home Assistant
entities, register discovery, write actions or endurance tests are introduced.

`components/bridgenet/decoder.h` is a bounded, allocation-free structural decoder.
`tools/bridgenet_cli/payload.py` provides the equivalent offline implementation.
Both adapt Nimbus `payload.py` at commit
`52e54c7a52411048d5a8c6ab6e3935a4fa179159`; see THIRD_PARTY_NOTICES.md.

| Command | Layout |
|---|---|
| `2010`, `200f` | Repeated ID, value, flag |
| `2020` | Repeated ID, value; observed traffic only |
| `2000` | Request IDs; synchronous reply mask and values in request order |
| `2001` | One request ID; synchronous value/min/max reply |
| `200e` | One ID and value/min/max |

IDs retain wire order. Width classes from the first ID byte are `00–1f` and
`c0–df` (one byte), `40–7f` (two bytes). Other classes have unknown width.
The `40–5f` class comes from Nimbus menu observations, not Aquanext validation;
its counter semantics and signedness are not inferred here. All classes remain
structural rules with device-specific evidence, not a universal protocol proof.

The decoder checks the complete payload length and preserves ordering, duplicates,
flags and offsets. Unknown meaning with known width does not prevent extraction.
Unknown width stops parsing at that entry: the valid prefix remains inspectable,
the status identifies failure, and the original payload retains the entire tail.
Malformed/trailing data never becomes a fully valid observation. Consumers must
check the aggregate status before updating a semantic state.

For `2000`, only full masks and empty (`00`) masks are accepted; partial masks
and requests exceeding the single-byte mask capacity are explicitly unsupported.
No speculative bitmap values are published. Broadcast requests do not identify
the register owner. A synchronous reply uses its responding slave; a value
broadcast uses its source master. Master/slave aliases are not assumed.

## Firmware capture contract

JSONL v1 raw records remain readable. Logical frames and successful own results
now include a `decoded` object with `status`, `consumed`, and `entries`.
Each compact entry is:

```text
[id, offset, width, flag_or_minus_one, has_limits, available, request_only]
```

Offsets point into `hex` for received values and synchronous read replies; a
request-only frame contains IDs without values. Observed `2020` response entries
refer to `query`, since their values are in the request, not the empty reply.
`query` retains synchronous request bytes. Passive reply context is copied only
when source/destination and command match the immediately preceding callback
frame; missing context produces `invalid_request` for read replies.

Decoding and log formatting run while draining the existing bounded event queue,
outside UART callbacks. Results are embedded in their original event, preserving
one sequence number per record. The queue stays at 64 entries; each entry now
also stores up to 32 context bytes. No register history is retained in firmware.

Offline `replay` retains the raw telegram summary and adds register summaries,
payload statuses and a minimal Aquanext temperature validation profile.
`diff.same_registers` compares those summaries without frame positions/grouping;
counts, commands, flags, availability and values remain significant.
The profile in `aquanext.py` uses explicit device/command/ID keys from the local
CSV. It does not import the Nimbus catalogue or infer temperatures from width.
Neither signedness, BCD, scaling, units nor `7fff` sentinel meaning are universal
properties of the structural layer. Limit bytes remain separate from value bytes.

## Offline validation

- `python3 tools/dev.py test`: 14 Python tests and both C++ suites pass.
- Differential tests cover thousands of reordered lists and truncated prefixes,
  mixed widths, nonzero flags, masks, unknown classes, malformed lengths and
  oversized inputs. Component tests exercise passive and active reply context.
- Available Aquanext stage 2/3 captures: 32 valid telegrams, all supported
  payloads structurally decoded. This includes `2010`, `2020`, synchronous
  `2000/6313`, and `2001/6126` followed by `200e`.
- Nimbus historical fixtures: 3,163 valid telegrams; 2,778 supported payloads
  decode successfully, 385 commands outside scope stay raw. The original framing
  exclusions remain visible: 48 noise items, one truncation, one CRC error.
- C++ and Python match on all 3,195 valid telegrams across both sources.
  For supported payloads, IDs/value bytes/flags also match the pinned Nimbus
  decoder. This validates structural compatibility, not Nimbus device semantics.
- The Aquanext profile reproduces `6313` = 20.2 °C and `6126` = 55.0 °C,
  with observed 40–70 °C limits. These do not redefine the HA 75 °C setting bound.
- The old composite `d69a` CSV layout splits structurally into `d69a` and
  `c29a`. Independent physical meaning for each is not asserted by this stage.

Reproduce the production C++/Python comparison from the repository root:

```sh
uv run --locked python tools/validate_replay.py captures/raw/stage2-connected-01.jsonl captures/raw/stage3-active-01.jsonl captures/raw/stage3-baseline-01.jsonl captures/raw/stage3-lock-final.jsonl
```

The validator also accepts historical ebusd raw-log files and public wire fixtures.
For new JSONL captures it additionally compares embedded results against Python.
It prints aggregate statuses and hashes only. Full cross-source reports and
private analysis remain in `.esphome/stage4-*.json`; private captures are not
committed. Public tests use synthetic data and the existing licensed wire fixture.

Configuration, Docker build and verification pass. Application size: 863,952 bytes;
each OTA slot: 1,835,008 bytes; headroom: 52.92%. Build/config logs stay private.

## Hardware validation

Encrypted OTA to `192.168.1.189` succeeded on 15 December 2026. The encrypted
API confirmed the existing name and MAC identity after reboot. Configuration
remains `allow_active_reads: false`; no session or active read was requested.

Private capture: `captures/raw/stage4-passive-01.jsonl`, 45 seconds, SHA-256
`32c6df85935405bff2a36580a780dcfae132f9941fa66ca6685dd725a8120d24`.

- 74 consecutive firmware events, one boot, no gap or TX event.
- 13 frame callbacks; all 13 embedded structural results match Python on the
  callback payloads, including explicit unsupported-command handling.
- Raw RX replay contains 12 complete CRC-valid telegrams (11 `2010`, one
  unsolicited `203b`) and a final fragment. The 12 complete telegrams exactly
  match the first 12 callbacks. `203b` was only observed, never sent.
- The final callback occurs immediately before collector disconnect, before the
  final UART debug chunk was exported. Only eight of the required fourteen wire
  bytes were exported. Its raw counterpart cannot be fully verified in this capture; it is not counted as a complete raw replay match.
  This is a capture-boundary limitation, not evidence of full raw completeness.
- Replay now reports pending bytes as a fragment on disconnect, gap, connection
  boundary or reboot instead of silently clearing them. Existing captures remain
  compatible; incomplete fragments never produce register values.
- Five statistics snapshots: passive throughout, not busy or wedged; successes,
  failures, arbitration losses, CRC errors and dropped events all zero.
- Free heap: 294,508 then 294,500 bytes; minimum 286,532; largest block 270,336
  bytes throughout. Maximum captured JSON record: 351 bytes. No reset or drift
  beyond the initial eight-byte change was observed in this short window.

This completes passive hardware validation for the observed `2010` structures.
`2020`, synchronous `2000` and deferred `200e` decoding are covered by historical
Aquanext captures; `200f` and broader combinations additionally use Nimbus replay
and synthetic tests. No fresh active register reads or universal device coverage
are claimed. Raw traffic capture remains subject to instrumentation boundaries;
no electrical timing or endurance claim is made.
