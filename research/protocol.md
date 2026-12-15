# BridgeNet protocol evidence

Source revisions and attribution are in the [research index](README.md) and
[third-party notices](../THIRD_PARTY_NOTICES.md). Aquanext facts below are distinct
from Nimbus observations and hypotheses. Current implementation structure and
export schema are in [architecture](../docs/architecture.md).

## Framing and transport decision

The initial 14 December 2026 audit inspected all upstream eBUS schema, hub and
frame decoder files. No Vaillant-specific command filter was found in the
transport. Frames carry numeric source/destination, PB/SB and payload, with
broadcast `fe`, master/master ACK and master/slave response paths. CRC-8 uses
polynomial `9b` over escaped bytes; `a9 00` and `a9 01` decode to `a9` and `aa`.
The existing transport was retained unchanged.

An initial comparison used the unchanged upstream C++ frame decoder and Nimbus
Python parser on `heat_request_20261007.log` and `idle_heat_long1.log`: 3,163 valid
telegrams and request/reply pairs matched, covering 14 PBSB commands. Maximum
payload/reply lengths were 16/9 bytes. There were 48 noise items, one truncation
and one CRC error outside that comparison. The initial bench reset the decoder
and inserted SYN boundaries per telegram: this established individual framing,
not continuous-stream synchronization or electrical timing. Vaillant-specific
upstream tests were not evidence of BridgeNet hardware support.

## Register layouts

Adapted from the pinned Nimbus payload decoder and checked against the Aquanext
experiments in the [hardware record](hardware-validation.md):

| Command | Structure |
|---|---|
| `2010`, `200f` | Repeated ID, value, flag |
| `2020` | Repeated ID, value, without flag; decoding received traffic does not authorize transmission |
| `2000` | Request list of two-byte IDs; synchronous reply mask followed by values in request order |
| `2001` | One request ID; synchronous value/min/max response |
| `200e` | One ID followed by value/min/max; deferred answer to a broadcast `2001` |

IDs are written in wire order. First-ID-byte classes `00–1f` and `c0–df` have
one-byte values; `40–7f` have two-byte values. `40–5f` comes from Nimbus menu
observations and has not been validated on Aquanext. Other classes have unknown
width; no unsupported class is assigned a guessed size. Two-byte value ordering
is little-endian in the examined data, but width alone does not establish type,
signedness, unit or sentinel interpretation. Nimbus counter-pair semantics and
`7fff` unavailability are not applied universally to Aquanext.

Only full `2000` masks and `00` without values have evidence. The per-register
bitmap interpretation for partial masks remains a hypothesis; production decoding
reports such masks as unsupported. More than eight response IDs cannot be
represented by the implemented single-byte mask. Flag bytes are preserved, not
assumed to be zero. Unknown-width tails and incomplete values stay raw.

A broadcast `2000` can be followed by `200f`; a broadcast `2001` by `200e`.
Transport send completion proves only sending, not a deferred answer. Correlation
uses command/register and a bounded observation window; multiple candidates
remain visible. The protocol does not provide a broadcast transaction ID proving
causality. Register identity must include the device; slave = master + 5 is not
universal and no alias is inferred.

## Cross-source decoder replay

Stage 4 compared production C++ and Python decoding on 3,195 valid historical
telegrams: 32 Aquanext stage 2/3 telegrams and the 3,163 Nimbus telegrams above.
All matched across languages. All Aquanext payloads were supported. Nimbus had
2,778 supported payloads and 385 commands outside scope; unsupported commands
remained raw. For supported payloads, ID/value bytes/flags also matched the pinned
Nimbus decoder. This establishes structural compatibility, not Nimbus device
semantics or support for its physical installation.

Public differential tests cover reordered/mixed-width lists, nonzero flags,
truncated prefixes, malformed lengths, unknown classes, masks and oversized
inputs. These are synthetic edge cases, not additional hardware observations.
Reproduction commands and selected real examples are in
[capture provenance](captures/README.md). Routine test/build reports are not
maintained as research.

## Transport and capture limitations

- Upstream has a 40-request queue and 32-peer table, but uses allocations for
  payloads/callbacks. The whole transport is not allocation-free.
- Its queue cannot be cancelled. A deadline or disabling while transport is
  pending locks rearming until reboot. A started handshake can still complete.
- Upstream rate limiting governs transaction starts/acquisition retries; an
  immediate NAK retry does not necessarily pass through the same rate gate.
  Do not equate an admission limit with an absolute per-physical-frame ceiling.
- Frame callbacks expose logical CRC-valid content, not damaged wire bytes.
  Own transactions are reported through a separate active callback path.
  Upstream fine-grained failures may require DEBUG logs; not all framing errors
  are hub counters. A raw UART stream is needed to investigate malformed traffic.
- Export sequences and drop counters detect instrumented losses, not every
  possible physical/UART loss. Block timestamps and counters are non-atomic;
  capture boundaries can omit part of a final raw frame after its callback.
- Nimbus reports that polling `203b` triggered rediscovery and reboot on another
  user's equipment. This is external evidence, not an Aquanext reproduction.
  No scan/reset experiment was performed here; do not send these commands.

## Aquanext semantics and original contract

The [supplied reference](../reference/README.md) owns names, options, units, bounds
and existing writes; it is not replaced by Nimbus mappings. The small current
validation profile interprets explicit temperature keys only.

The original `d69a` composite definition structurally decomposes into `d69a` and
`c29a`. Preserve the legacy interpretation and raw bytes; independently assigning
physical meaning to each register remains unproven. `da46` is observed but unnamed.
Other retained leads include `ca2a`, `712b`, `7e2b`, `2010/0591`, serial `2031` and
`63a0`; none was newly searched during stage 4.

The owner's May 2026 report says `63a0` works but physical sensor position remains
uncertain. Their holiday `2071` interpretation and unreliable complete read were
recorded in the audit. Seven zero bytes on Nimbus do not invalidate an Aquanext
holiday observation. The original HA time templates use the current UTC offset;
future parity must address daylight-saving transitions explicitly.

The error template states Hybrid/Nimbus provenance and device-dependent meaning.
The table is retained, but is not experimentally validated in full on Aquanext;
a future implementation must preserve the raw error code. Likewise an observed
maximum setpoint is not permission to silently replace a reference bound.

## Typed command encoding qualifications

The stage 5 setting encoders follow the original reference's `200e`/`2020`
destinations and scalar types; they do not imply successful real writes.
The [ebusd built-in type definitions](https://github.com/john30/ebusd/wiki/4.3.-Builtin-data-types)
identify VTM as minute-first binary time, HDA as a four-byte binary date including
weekday, and SIN as signed LE with a replacement value outside its normal range.
The clock encoder follows the local CSV's VTM + HDA six-byte intent; it does not
append Nimbus's observed extra byte. One authorized Aquanext trial subsequently
produced matching device broadcasts; see [hardware evidence](hardware-validation.md#clock-write-validation).
The holiday reference accepts seven raw bytes: typed encoding preserves the
known active-state/date layout and requires the caller to supply the otherwise
unproven flag. The stop pattern is preserved exactly. Neither clock nor holiday
read-back confirmation is claimed by this implementation.

## Native energy total research

The [owner's U7.1 TOTAL reading](hardware-validation.md#user-menu) was 4232 kWh
on 15 December 2026. The owner confirmed it was unchanged and that the heater had
not run since. This is an IHM index, not an independently measured electrical total.

Inspection of the existing captures found no defensible match using 16/24/32/48/64-bit
integers, LE/BE ordering, assembled 32-bit words, BCD, float32/64, decimal scales,
fixed-point scales or conversions from Wh, kJ and 10 kJ. Near-matches that crossed
ID/value or min/max boundaries, or reused decoded holiday fields, were rejected.
Timer payload coincidences did not match the index or behave as a cumulative
counter. Historical variation and integer display rounding were allowed; no
counter increase was assumed after the owner's clarification.

Twenty-four bounded generic read transactions followed, with no write window:

| Candidate / request | Observed result |
|---|---|
| Reference `712b`, `2001` → `fe` | `77` → `fe` `200e`: `71 2b bc 70 a0 05 bc 70`; LE value/min/max = 28860/1440/28860 |
| Reference `7e2b`, `2001` → `fe` | `77` → `fe` `200e`: `7e 2b 00 01 00 00 2d 17`; LE value/min/max = 256/0/5933 |
| External Nimbus lead `52d9`/`53d9`, `2000` → `7c` | `00` availability mask, no value; separate `2001` requests had no matching `200e` reply within 10 seconds |
| D9 pairs `40/41`, `42/43`, `44/45`, `46/47`, `48/49`, `50/51`, `54/55`, `56/57`, `5c/5d`, `2000` → `7c` | Every two-ID request returned `00` |
| Single-ID reads of each tested D9 pair's low-word candidate, including `52d9` | Every request returned `00`; no assumption that a 32-bit value needs two IDs |

D9 shorthand above retains the `d9` suffix on both IDs. The
[pinned Nimbus source](https://github.com/koszoaron/ebusd-ariston-nimbus/blob/52e54c7a52411048d5a8c6ab6e3935a4fa179159/docs/protocol.md#measurements)
identifies its `52d9`/`53d9` as a 32-bit electrical counter in 10 kJ units;
that is external-device evidence, not an Aquanext mapping. None of the returned
values matched the IHM total under the tested interpretations. A lone `00`
mask means no returned value, never zero kWh.

No energy register or scale is qualified. This does not establish that the
counter is absent from BridgeNet. The next physical observation is navigation
into U7.1 TOTAL during passive capture, grouped with the pending IHM checks.
Read sessions were closed and normal acquisition restored; no firmware change,
compilation, OTA, scan/reset command or parameter write was performed.
Private read sources: `captures/raw/energy-total-*-20261215-01.jsonl`.

## SILENT candidate

The [owner IHM inventory](hardware-validation.md#owner-ihm-inventory) records
SILENT access and its reported state. Register `0b21` remains an owner-proposed
candidate; the supplied Aquanext CSV does not define this mapping.

Passive observation on 15 December 2026 covered two owner-operated IHM ON/OFF
cycles and a separately identified navigation-only phase. The first ON was
validated without leaving the menu. The second used SET → select ON → SET →
Menu twice to return home; final OFF was validated and followed by return home.
Neither `0b21` nor byte-reversed `210b` appeared in the captured RX bytes.
Values of decoded registers common to ON/OFF windows were unchanged; other
traffic, including `2050`/`2051`, did not establish a SILENT field or encoding.
Both captures reported no export gaps, which does not prove lossless reception.
Final OFF is owner IHM evidence, not an independently decoded bus state.

The read allowlist does not filter passive UART or frame logging. Normal
acquisition remained running; no research query or gateway write was sent.
This passive experiment did not identify a register or encoding. A subsequent
[authorized generic register trial](hardware-validation.md#silent-generic-register-trial)
established read/write adoption of `0b21` values `0`/`1` and restoration, with
independent reads. Its correspondence to SILENT still needs IHM correlation;
the standard switch is now implemented for the pending HA/IHM verification.

Private passive sources under `captures/raw/` (no replay performed):

| Source | SHA-256 |
|---|---|
| `silent-ihm-passive-20261215-01.jsonl` | `6f3ad091d4f59302d8e89f5573763ca5cb39128d2f7483216219bc07667ac71b` |
| `silent-ihm-passive-20261215-02.jsonl` | `ea47b6cdbfbf91d0e82eae94f70f198e63d69fffc27d8fb6aff54c89c1b76461` |

## Open questions

- Establish independent semantics for the current-heating-mode subregisters.
- Resolve sentinel/missing-value handling and limits per Aquanext register, including
  the reference's setpoint-bound discrepancy recorded in the hardware experiment.
- Establish Aquanext-specific error applicability and correct holiday/time-zone
  behavior before functional parity claims.
- Validate any future partial-mask rule or unknown width class from evidence,
  rather than adapting the parser speculatively.
- Keep sensor-position uncertainty for `63a0` and unnamed reference leads open;
  their presence here does not authorize new reads or discovery.

## Clock broadcast history

Offline inspection after reduced-setpoint validation covered all eleven local
Aquanext JSONL captures and the two pinned Nimbus historical logs. This did not
re-run firmware tests or contact equipment. The full per-source report and hashes
are private in `.esphome/clock-history-analysis.json`.

### Aquanext

The eleven captures span 621.815 seconds in total across separate connections,
including 5.055 seconds off bus; they contain 267 complete CRC-valid telegrams.
There are zero `2070` telegrams in UART replay and zero matching firmware frame
callbacks, during passive observations, read sessions and the normal/reduced
setpoint trials. No export gap marker is present, but known boundary fragments
and physical-capture limits still apply. The sum is not a continuous ten-minute
observation and cannot establish a minimum period or absence of broadcasts.

No spontaneous clock cadence or trigger is established on this Aquanext. The
reference `b,dhw,clock,...fe,2070` defines passive decoding, not a way to request
the clock. No active clock query is documented in that reference. A menu action,
boot event or rare period could be relevant, but these remain untested questions;
no such action or scan is inferred or performed.

### Nimbus (external evidence)

| Public source | Observed span | Clock messages | Inter-arrival min / median / max |
|---|---|---|---|
| `heat_request_20261007.log` | 239.895 s | 12 | 19.186 / 19.956 / 20.644 s |
| `idle_heat_long1.log` | 453.034 s | 23 | 19.143 / 20.002 / 20.447 s |

All 35 are CRC-valid, from master `70` to broadcast `fe`, with seven payload
bytes. All decode to valid calendar fields using VTM + HDA, preserving the extra
byte. No clock telegram includes an ebusd transmit segment. The heat-request
fixture is documented upstream as spanning a setpoint change that starts the
compressor; regular broadcasts occur before and after that transition. The idle
fixture also contains regular broadcasts. This is consistent with periodic clock
announcements by that installation's Sensys; no observed clock request or heating
transition is required to explain them. It does not prove absence of all possible
triggers, and is not evidence that Aquanext broadcasts every twenty seconds.
Minimal original wire excerpts and timestamps are in
[capture provenance](captures/README.md#nimbus-clock-cadence-external-device-evidence).

### Implications for clock setting

Do not wait indefinitely for an assumed Aquanext broadcast, or invent an active
query from a broadcast definition. An outgoing `2070` echo or successful send
cannot confirm clock adoption. The subsequent [authorized trial](hardware-validation.md#clock-write-validation)
obtained two matching Aquanext broadcasts after the firmware confirmation timeout;
this does not establish a regular cadence or a reliable automatic confirmation path.
Owner IHM observation must still be arranged before an authorized clock write. Existing firmware
clock writes deliberately remain `unconfirmed` rather than claiming adoption.
The local CSV's six-byte VTM + HDA encoder must not gain Nimbus's seventh byte
without Aquanext-specific evidence. Automatic synchronization remains deferred
behind the default-off stage 6 switch and a validated confirmation path.
