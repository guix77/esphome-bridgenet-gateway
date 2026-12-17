# Minimal capture evidence

These excerpts are selected from the owner's Aquanext captures recorded on
15 December 2026 with the Stick described in the [hardware record](../gateway-validation.md).
They are original escaped UART RX wire bytes, not reconstructed telegrams.
Source captures remain private under ignored captures/raw/. No MAC address, LAN IP,
Wi-Fi/API key, boot ID or identifying connection metadata is included.

## Selected structures

[aquanext-wire.txt](aquanext-wire.txt) contains four complete telegrams, one per
line. Original byte order, addresses, payload, CRC and reply/ACK bytes are
unchanged. Timestamps, JSON wrappers, idle SYN delimiters, unrelated traffic and
TX duplicates are omitted. No address or value substitution was performed.
The numeric bus addresses are protocol roles, not per-unit identities.
The completion sequence identifies the source RX event that released the telegram
at its closing SYN; it is not the first byte's timestamp.

| Excerpt line | Command | Private source basename | Completion event sequence |
|---|---|---|---|
| 1 | `2010` | `stage2-connected-01.jsonl` | 338 |
| 2 | `2020` | `stage3-baseline-01.jsonl` | 49184 |
| 3 | `2000` | `stage3-active-01.jsonl` | 49 |
| 4 | `200e` | `stage3-active-01.jsonl` | 82 |

The excerpts demonstrate the composite `2010` list, a grouped `2020` list,
a synchronous `2000` reply and a deferred `200e` value/limits message. The
`2001` send is not included: the `200e` excerpt alone proves neither request
causality nor response latency. Timing claims in the hardware record depend on
the private source, not these timestamp-free excerpts.

[aquanext-boundary.txt](aquanext-boundary.txt) contains only the final eight-byte
unfinished wire fragment from stage 4, cut at collector disconnect. It needs
fourteen bytes to form its declared telegram. No bytes were filled in; offline
framing reports `truncated`, and full JSONL replay reports `fragment` at disconnect.
It is evidence of a capture boundary, not a bad CRC or physical bus failure.

## Original source hashes

The hashes below identify the private, unmodified source JSONL, not these excerpts.

| Private basename | SHA-256 |
|---|---|
| `stage2-connected-01.jsonl` | `69f7e368f6931219bfc2169ee0bb1e9cc809403520bfec1d2cab646a270d6cdb` |
| `stage3-baseline-01.jsonl` | `fb9fef16e0a1152a6197760f265e24f3725e5ab0c77f89b8604a643da181f0b5` |
| `stage3-active-01.jsonl` | `68a568571d91aa1575bc71e90e51322715618c0b0f21241295d62def5bddbe4d` |
| `stage3-lock-final.jsonl` | `799136630037c2d774c4086122c0876e8da2814b4b6afc39df42a12c3c0da9a0` |
| `stage4-passive-01.jsonl` | `32c6df85935405bff2a36580a780dcfae132f9941fa66ca6685dd725a8120d24` |

## Reproduction and provenance

From the repository root:

```sh
uv run --locked python tools/validate_replay.py research/captures/aquanext-wire.txt research/captures/aquanext-boundary.txt
```

Expected: four valid supported telegrams, one truncated item, four C++/Python
comparisons, no decoding of the unfinished fragment. This host-only check needs
no device, firmware build or credentials. JSONL replay and register summaries use the CLI
workflow described in the [Developer guide](../../docs/developer.md#passive-capture-and-offline-analysis).

The existing [Nimbus wire fixture](../../tests/fixtures/nimbus-wire.txt) is the
single public copy of the first twenty wire telegrams from pinned Nimbus
`tests/fixtures/heat_request_20261007.log`, timestamps removed. It is not duplicated
here. Full public historical Nimbus captures used for replay are available in
that upstream repository at the revision listed in [sources](../README.md).

Aquanext excerpts are owner-supplied evidence distributed under this repository's
GPL v3; Nimbus material retains its existing GPL v3 provenance. See
[third-party notices](../../THIRD_PARTY_NOTICES.md). Do not infer sensor calibration,
full HA coverage, or another device's compatibility from these examples.

## Stage 5 grouped-read comparison

[stage5-group-wire.txt](stage5-group-wire.txt) selects the first grouped
`2000` request/reply for `6413` + `6313`, the subsequent individual reads and
one arbitration noise item. Original escaped bytes, CRC, replies and ACKs are
unchanged. JSON/identity metadata and unrelated traffic are omitted; timing below
is the relative software RX-block completion time, not electrical timing.
Source: private `captures/raw/stage5-group-01.jsonl`, SHA-256
`2efc7015aa0d837dc5a74dd6ef742fcd66fd8291fafca6aaac045ca525dc74c0`.

| Line | Query / item | Relative completion ms |
|---|---|---|
| 1 | `64136313` | 6195 |
| 2 | `6313` | 21159 |
| 3 | `noise` | 50771 |
| 4 | `6413` | 56199 |

The complete telegrams are CRC-valid; the short noise item is not a device or
register value. The grouped mask is full. Values and arbitration limitations are
interpreted only in the [hardware record](../gateway-validation.md).

## Normal setpoint writes

[normal-setpoint-write-wire.txt](normal-setpoint-write-wire.txt) contains the
three authorized `31` → `fe` `200e/6126` writes, each followed by the first
subsequent valid `77` → `fe` `200e/6126` value/limits observation. Original escaped
bytes, CRC and order are unchanged; identifying metadata, idle delimiters and
unrelated traffic are omitted. These six telegrams are not the full capture.
Values are 55, 54, 55 °C; no other setting write is included or authorized.
The paired observations alone do not prove exclusive causality; additional
verification requests and final independent read-back are retained privately.
Source: `captures/raw/stage5-normal-write-01.jsonl`, SHA-256
`57bd6dd92b3acb841cedf96d46a2d146513b343b63f00b706707a86898dbf02c`.

The outbound command has one value, while the received reply has value/min/max.
The generic read-payload decoder must not interpret the outgoing write as a
three-value observation. All six telegrams are CRC-valid wire evidence, not
instructions to replay writes. See the [hardware results](../topics/aquanext/controls.md#normal-setpoint-write-validation).

## Reduced setpoint writes

[reduced-setpoint-write-wire.txt](reduced-setpoint-write-wire.txt) retains each
of the three `31` → `fe` `2020/6226` writes and its first subsequent valid
`77` → `fe` `200e/6226` value/limits observation. Original escaped bytes, CRC and
order are unchanged; identifying metadata, idle delimiters and unrelated traffic
are omitted. Values are 45, 44, 45 °C. These six telegrams are not the full capture;
independent verification requests remain in the private full-resolution source.
Source: `captures/raw/stage5-reduced-write-01.jsonl`, SHA-256
`0b861deb3ba8fc1f91e59cc024d0e309d1f12aaf39b079c68873e12c655511ef`.

## Schedule mode writes

[schedule-mode-write-wire.txt](schedule-mode-write-wire.txt) retains each of the
two authorized `31` → `fe` `2020/c028` writes and its first subsequent valid
`77` → `fe` `200e/c028` value/limits observation. Original escaped bytes, CRC and
order are unchanged; identifying metadata, idle delimiters and unrelated traffic
are omitted. Values are Always on (`2`), then restored Schedule (`1`), with limits
`1`–`2`. These four telegrams are not the complete capture; explicit independent
verification reads remain in the private source. The paired excerpts alone do not
establish exclusive causality.

Source: `captures/raw/stage5-schedule-write-01.jsonl`, SHA-256
`ec3b6809a87f56581f4722db4172d72f1ffd4182db2279d4ea4ad9e40373b2a5`.
See the [hardware interpretation](../topics/aquanext/controls.md#schedule-mode-write-validation).

## Heating mode writes

[heating-mode-write-wire.txt](heating-mode-write-wire.txt) retains the two
`31` → `7c` `2020/de89` writes and each first subsequent `2000/de89` verification
transaction, with replies Comfort (`1`) then restored Green (`0`). All four are
CRC-valid. Original escaped bytes, CRC, replies/ACKs and order are unchanged;
identifying metadata, idle delimiters and unrelated traffic are omitted.
Completion event sequences are 5374, 5415, 5612 and 5650. Additional independent
reads remain in the private source.

Source: `captures/raw/stage5-heating-mode-write-01.jsonl`, SHA-256
`ebcbffb154c964ede2dd42a66719831ff7ec7349d70c85ee13a99fa7fe2ff9a2`.
See [hardware interpretation](../topics/aquanext/controls.md#heating-mode-write-validation).

## Clock write

[clock-write-wire.txt](clock-write-wire.txt) retains the single authorized
`31` → `fe` `2070` write followed by both subsequent `77` → `fe` clock broadcasts.
All three are CRC-valid; original escaped bytes, CRC and order are unchanged.
Idle delimiters, identifying metadata and unrelated traffic are omitted. The
six-byte write encodes 2026-12-15 11:33, Tuesday. Both seven-byte observations
match these fields and preserve the unexplained trailing bytes `0c` and `00`.
The observations arrived 30.606 and 31.083 seconds after the host write-intent
timestamp; these are software export timings, not electrical measurements.

Source: private `captures/raw/stage5-clock-write-01.jsonl`, SHA-256
`58cc6fc791ef8fb585efe67dc524f93d77b16b0a6fd91e3eb0bb037b62836c0b`.
These excerpts are evidence, not instructions to transmit. See
[hardware interpretation](../topics/aquanext/clock.md#clock-write-validation).

## Clock confirmation

[clock-confirmation.jsonl](clock-confirmation.jsonl) selects the pre-write device
clock, admission/send/result events and matching device adoption for the advanced
API offset and subsequent automatic restoration on 16 December 2026. All retained
fields, event order within each phase, payload bytes, firmware `ms` values and
host UTC timestamps are unchanged. `phase` is added to distinguish the captures.
Boot/sequence identifiers, device/entity identifiers, unrelated traffic and other
fields are omitted. These are firmware frame/event callbacks, not a complete wire
capture. Both private RX replays independently contain exactly one CRC-valid own
`31` → `fe` `2070` write, and neither source has an export gap. Host delivery times
must not replace firmware `ms` values when calculating confirmation latency.

Private sources:

- Advanced API: `captures/raw/clock-confirmation-offset-20261216.jsonl`, SHA-256
  `3d99cab8fd805e4340c42268b0e09ce3f962abea86cc7a6f3689bde190af9876`.
- Automatic: `captures/raw/clock-confirmation-auto-20261216.jsonl`, SHA-256
  `73cbb4e68ee635e85f48393dd1338b1947b2d53db5a20d95d76f294627ed7eb1`.

These excerpts are evidence, not instructions to transmit. See
[hardware interpretation](../topics/aquanext/clock.md#api-and-automatic-clock-confirmation-16-december-2026).

## Corrected passive clock publication

[stage6-clock-publication.jsonl](stage6-clock-publication.jsonl) selects ten
CRC-valid `77` → `fe` `2070` frame callbacks and their ten subsequent Device clock
native API states from private `captures/raw/stage6-reads-01.jsonl`, SHA-256
`c088f8b684b714d44c37c5ea0322c38deeb3a1e7d0b0fd6b98d4dc76c7f929b4`.
The initial subscription snapshot is excluded. Original software-export UTC
timestamps, callback uptime, protocol addresses/command, payload bytes and API
state/missing-state values are unchanged. Identifying API keys/device IDs, boot
IDs, sequence numbers and unrelated traffic are omitted; the entity metadata name
`Device clock` replaces its numeric API identity. These are selected payload/API
records, not complete wire telegrams or the complete capture.

The seventh clock byte is retained. Each API timestamp matches the local device
fields converted with the configured Paris timezone, including repeated fields.
Software timestamps do not measure electrical bus timing. Hardware interpretation
and the observed cadence are in the [validation record](../topics/aquanext/clock.md#corrected-publication-and-standard-acquisition).

## Continuous acquisition lifecycle

[continuous-acquisition-lifecycle.jsonl](continuous-acquisition-lifecycle.jsonl)
selects seven diagnostic snapshots from the two private continuous-acquisition
captures identified in the [hardware record](../topics/aquanext/acquisition.md#continuous-normal-acquisition).
Original uptime, state/authorization booleans and selected counters are unchanged;
identifying boot IDs, sequence numbers, absolute timestamps, memory diagnostics
and unrelated traffic are omitted. `phase` names are added editorial labels, not
firmware fields. These are state snapshots rather than wire telegrams or complete
captures. The record distinguishes automatic reads, research expiry, write-window
closure, passive pause and resume without new authorization.

## Nimbus clock cadence (external-device evidence)

[nimbus-clock-wire.txt](nimbus-clock-wire.txt) retains three consecutive original
`70` → `fe` `2070` broadcasts bracketing the documented heat-request change in
pinned Nimbus `tests/fixtures/heat_request_20261007.log` (revision in the research
source index). Escaped bytes and CRC are unchanged; timestamps are moved to this
table, and unrelated traffic is omitted. This is GPL v3 Nimbus evidence, not an
Aquanext clock capture. Original source SHA-256:
`7a8a00fa155e40c1cd2ca9f5139d856b6dd36db61a9fa1647969ec47ddee5d6a`.

| Line | Original log timestamp |
|---|---|
| 1 | `2026-10-07T20:14:41.426000+02:00` |
| 2 | `2026-10-07T20:15:01.701000+02:00` |
| 3 | `2026-10-07T20:15:21.329000+02:00` |

The complete 35-message cadence analysis is in
[protocol research](../topics/aquanext/clock.md#clock-broadcast-history). These selected
telegrams alone do not establish all conditions or transfer Nimbus behavior to
Aquanext. No bytes are instructions to transmit.

## Read-only API publication

[readonly-publication.jsonl](readonly-publication.jsonl) selects the current-target
sensor's three valid API reports from private `captures/raw/stage6-readonly-01.jsonl`,
SHA-256 `bd0f3ec4857082b80ba6d0b5d1e2230c8061220fe31e5e3376686cf0439d3e3e`.
Original elapsed seconds, state and missing-state flags are unchanged; numeric
entity/device keys, UTC metadata and unrelated messages are omitted. The target
was identified from the separately saved API entity listing, not guessed from its
value. The first record is the initial subscription snapshot; only the following
two establish the observed 60.006-second publication interval. This is native API
output, not a wire telegram or a full capture. All raw UART events remain private
at their original resolution; existing wire fixtures already cover their layout.

## Aquanext Holiday end publication

[holiday-end-observations.jsonl](holiday-end-observations.jsonl) selects four
CRC-valid firmware frame events from the private captures below. Payload bytes,
source/destination, command, status and software uptime are unchanged. Identifying
boot/sequence metadata, absolute timestamps and unrelated traffic are omitted;
`phase` is editorial. These are decoded frame events, not a wire replay or a
complete capture. The inactive event preceded the IHM activation; it alone does
not establish exclusive causality for the earlier stop command. Native API and
owner HA observations are recorded in the [hardware evidence](../topics/aquanext/holidays.md#holiday-end-read-publication-15-december-2026).

| Private source under `captures/raw/` | SHA-256 |
|---|---|
| `holiday-end-gateway-20261215.jsonl` | `283eba39f3d975e45259cf5d450878b405d0803c4596c5b17556a196710b1397` |
| `holiday-end-ihm-20261215.jsonl` | `b43acb14ed3b36a1665ef877365ee2288ca4567d920a2126a173d052182985f8` |
| `holiday-end-final-observation-20261215.jsonl` | `4f7453b1f1331fddd77a37cebf16e51ba5ec4898043cabd2ccb84baadddb8df3` |
