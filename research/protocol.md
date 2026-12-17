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
one-byte values; `40–7f` have two-byte values. `40–5f` initially came from Nimbus menu
observations; the later [Aquanext counter reads](#native-lifetime-energy-candidates)
also return two-byte words in this class. Other classes have unknown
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
The table is retained in the supplied reference, but is not experimentally
validated in full on Aquanext. The current publisher preserves the raw code
without Hybrid/Nimbus labels; the stored-history correlations below do not
qualify active-error labels. Likewise an observed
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
unproven flag. The stop pattern is preserved exactly. Current clock confirmation has [hardware evidence](hardware-validation.md#api-and-automatic-clock-confirmation-16-december-2026).
Holiday confirmation is implemented but remains unqualified on hardware;
[date adoption](hardware-validation.md#local-holiday-preparation-and-explicit-programming-16-december-2026)
and firmware confirmation are separate evidence levels.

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

At this stage no energy register or scale was qualified; the negative D9
results did not establish that the counter was absent from BridgeNet. The later
[DA-family readings](#native-lifetime-energy-candidates) supersede the search
conclusion, while differential calibration remains outstanding.
Read sessions were closed and normal acquisition restored; no firmware change,
compilation, OTA, scan/reset command or parameter write was performed.
Private read sources: `captures/raw/energy-total-*-20261215-01.jsonl`.

On 16 December, the owner navigated to U7.1 TOTAL while a 36.7-second capture
ran alongside unchanged standard acquisition, and reported 4232 kWh again.
No additional research request or parameter write was sent, and no export gap
was recorded. Initial decoding found no direct match in the decoded register
values; this does not exclude other encodings or unclassified payloads. The
capture includes CET commands `2038`, `2050` and `2051`; the later
[weekly-schedule analysis](#weekly-schedule) concerns `2051`, not energy. No
energy semantics are established for `2038` or `2050`. Private source:
`captures/raw/energy-total-ihm-20261216-01.jsonl`.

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

## Native lifetime energy candidates

The 16 December findings below consolidate the owner-supplied research snapshot; see
[provenance and reconciliation](README.md#december-2026-consolidation). They record
existing observations, not experiments performed during consolidation. A lone `00`
response means unavailable, distinct from a missing response or an actual numeric zero
such as `01 00 00`. IDs remain in wire order. Unless stated otherwise, active reads used
`2000` at destination `7c`; the leading response `01` is availability information, not
part of the numeric value. Words are little-endian in these observations. Successful
reads do not qualify writes.

Single `2000` reads at `7c` returned these six words:

| Register | Raw response |
|---|---|
| `40da` | `01 72 40` |
| `41da` | `01 17 00` |
| `52da` | `01 f6 f2` |
| `53da` | `01 0d 00` |
| `54da` | `01 7c 4d` |
| `55da` | `01 09 00` |

Combine each pair as `low_word + 65536 * high_word`.

| Pair | Initial uint32 | Candidate kWh (raw / 360) |
|---|---:|---:|
| `40da/41da` | 1523826 | 4232.850 |
| `52da/53da` | 914166 | 2539.350 |
| `54da/55da` | 609660 | 1693.500 |

Exact additive identity: `1523826 = 914166 + 609660`. The local display U7.1 showed
**4232 kWh**. One count likely represents 10 kJ, i.e. 2.777… Wh, since 1 kWh = 3600 kJ.
This scaling gives 4232.85 kWh, consistent with a display truncating to whole kWh. This
is a strong match, not yet a differential calibration. The two component counters may
represent heat pump and resistive heating consumption; their assignment and precise
accounting boundaries remain unverified. Do not label either component as resistance
yet. A high resistance fraction would be surprising for predominantly Green operation;
historical faults could be relevant, but causality is not established.

External corroboration: [FransO's Nuos Split register scan,
2025-05-10](https://community.home-assistant.io/t/ariston-group-integration-via-ebusd/738887/279)
provided the same register family. The previously derived Nuos identity was 168408 =
159408 + 9000. The numerical interpretation above is from our own AquaNext measurements.

Next validation: read all six words after an ordinary heat-pump-only cycle; compare
deltas to HA heating-source history and the independent electrical meter over the same
interval. Allow for standby consumption, estimation error and counter update timing. No
dedicated forced cycle or extra instrumentation required. Standard now exposes
[the total and two neutral diagnostic subcounters](../docs/entities.md#energy-counters),
without assigning either component to a heating source. The implementation uses
explicit paired reads; the earlier individual-word observations do not establish
their behavior. A later [post-OTA observation](hardware-validation.md#standard-da-energy-acquisition-after-ota)
qualifies initial paired acquisition and API publication on this installation. Differential calibration and lifetime/reset behavior
remain open; no new observation or experiment is implied by implementing entities.
Raw counts are preserved for research.

### Earlier unsuccessful energy leads

The unavailable `xxd9` family, including `52d9/53d9`, remains distinct from DA.
The [earlier energy search](#native-energy-total-research) retains exact D9 attempts and
`712b`/`7e2b` values, bounds and raw responses. Neither latter value is established as
energy; similar values occur on other BridgeNet products and `712b` could be a legacy
time-based setting. The negative duration-register results are in the [cross-device
batch](#negative-results-and-deferred-cross-device-leads).

## Weekly schedule

Passive `2051` captures match the configured daily normal-temperature window
11:00–20:00.

- First byte: `0x0d` or `0x1d` where `d` is the hexadecimal day index 0–6 (notation, not a literal fixed byte); high nibble selects the half-day.
- Second byte: `07`, observed constant; meaning unresolved.
- Next 12 bytes: 24 half-hour nibbles, `0` reduced and `5` normal in the observed schedule.
- Morning payload: `000000000000000000000055` (normal 11:00–12:00).
- Afternoon payload: `555555555555555500000000` (normal 12:00–20:00).
- All seven morning indices and five afternoon indices appeared in valid captures. Afternoon `13` and `15` were not seen. Do not infer that missing blocks are empty or that all seven days were independently captured.
- The physical UI supports a common daily schedule and individual daily schedules. Storage/broadcast behavior across these modes and the day-name mapping remain to be verified.

The `2050` frames remain a candidate for related configuration. Previous community work
on Nuos Plus described the same half-hour representation; see the [BridgeNet community
thread](https://community.home-assistant.io/t/ariston-group-integration-via-ebusd/738887).
The snapshot reports an independent local match; the exact community encoding post is
not identified in the existing repository references, so attribution remains unresolved.

Future: read native schedule, expose it in HA, then consider writes separately after
qualifying the protocol and complete block semantics. Do not assume a write format from
a passive broadcast.

## Error history (P30)

`2002`, destination `7c`, payloads `04 00` through `04 09`. These were sent as bounded,
explicitly authorized research transactions because the existing API classifies the
command as potentially modifying. No changes were observed; sessions were closed and
normal acquisition restored.

| Payload | Raw response | Local display correlation |
|---|---|---|
| `04 00` | `ff 00 a1 01 1a 0c 08 01 0e 00 1a` | Slot 9, 046, 2026-12-08 |
| `04 01` | `ff 00 b2 01 ff ff ff ff ff 00 1a` | Slot 8, 053 |
| `04 02`–`04 08` | `ff 00 af 01 ff ff ff ff ff 00 1a` | Slots 7–1, 334 |
| `04 09` | `ff 00 a1 01 ff ff ff ff ff 00 1a` | Extra record, not shown in the previously inspected UI slots |

The repeated sequence of seven 334 faults is compelling evidence for the record ordering
and code mapping. Raw bytes 3–4 (one-based positions) map `a1 01` → 046, `b2 01` → 053,
`af 01` → 334 on this installation. Treat the two bytes as raw identifiers; uint16 LE
(417, 434, 431) is a convenient representation, not proof of the complete field
encoding. External boiler tables use different mappings, so the AquaNext dictionary must
be model-specific. Bytes 5–7 (one-based) in the first record (`1a 0c 08`) match
year/month/day = 2026-12-08. Time encoding, flags, zone, trailing bytes, missing dates
and the semantics of the extra slot remain open. `04 09` is not identical to `04 00`
because it lacks the date.

Sources: [ysard's Mira C Green ebusd
CSV](https://github.com/ysard/ebusd_configuration_chaffoteaux_bridgenet/blob/master/mira_c_green.csv),
[wrongisthenewright's BridgeNet
CSV](https://github.com/wrongisthenewright/ebusd-configuration-ariston-bridgenet/blob/main/ariston.csv).
These are cross-device references, not authoritative AquaNext error dictionaries. No
fault descriptions are published here; verify any future labels against the exact
product manual.

The [Standard history diagnostic](../docs/entities.md#error-history) now implements
one startup acquisition and one aggregate field with raw identifier fallback and
valid observed dates. Time decoding and descriptive labels remain unimplemented
until qualified. Keep current/active error
handling (`2004`) separate from stored history; no-fault representation and mapping of
spontaneous events are not yet established. The [active-error research topic](topics/error/README.md)
tracks these questions separately; no active-error read request is identified.
No need to provoke faults.

## Firmware identification

`2002 / 00 00 00` to `7c` returned:

```
00 22 00 03 01 02 07 00 01 00 00 20 20 00 08 00
```

Bytes 4–6 (one-based positions) match P19 MB SW **3.1.2** on the local UI. Strong match
for main board firmware version; other bytes unqualified. The owner inventory records
P20 HMI SW **4.2.8**; that complete version is not present as a direct sequence in this
response. Standard implements the [main-board text diagnostic](../docs/entities.md#main-board-firmware-version)
using one initial request; implementation does not add a new hardware validation.
Reading the HMI independently remains a candidate; destination must be
established from actual topology/captures. `2031` serial/identity and `2050` schedule
metadata also remain possible low-priority leads.

## Installer parameters and temperature candidates

The original local note records one `2000` read per register for `63a0`,
`68a0`, `738e` and `6e8b`; these are snapshots, not differential tests.

| Register(s) | Local raw/value | Status |
|---|---|---|
| `738e` | `01 f4 01` = 50.0 °C | Strong match P6 I-M TMIN |
| `6e8b` | `01 6c 02` = 62.0 °C | Strong match P12 PV TSET |
| `49ac`, `4aac`, `42ae`, `49ae` | all `01 1e 00` = 30 | Candidates P32 antibacterial interval; units/roles not established individually |
| `68a0` | `01 22 00` = 3.4 °C | Candidate P29 superheat |
| `63a0` | `01 f5 01` = 50.1 °C | App temperature on external Nuos Split; matched local dome at this reading; expose separately |
| `62a0` | `01 00 00` = 0 | Unknown; Nuos Split reports bit 15 during heating |
| `6d13` | `01 d9 00` = 21.7 °C | Unknown temperature candidate |
| `d140` | `01 37` = 55 | Unknown byte; potential configuration-change counter |

Existing P4/P5/P7–P10, P16 and P21–P28 register correspondences remain in the [owner IHM
inventory](hardware-validation.md#owner-ihm-inventory). P25/P26 ordering was disputed
in external sources. The [owner's 16 December heating observation](hardware-validation.md#p25p26-owner-ihm-and-ha-correlation-16-december-2026)
correlates P25/`6613` and P26/`6c13` between IHM and HA, supporting the existing
reference order. P29's displayed value matched their difference, but no
simultaneous `68a0` reading was supplied, so its mapping remains unconfirmed.
P29's recorded IHM value of 5 °C and the later 3.4 °C candidate are separate
observations, not a simultaneous match. P3 antibacterial setpoint has [independent
write/IHM evidence](hardware-validation.md#antibacterial-temperature-write-validation).
P6/P12 are implemented as Standard read-only installer diagnostics; the snapshot
matches above remain their interpretation evidence, not differential validation.
Do not introduce writable installer entities solely from successful reads.

### Additional temperature candidates (idle snapshot)

| Register | Raw response | Candidate scale °C |
|---|---|---:|
| `60a0` | `01 46 01` | 32.6 |
| `61a0` | `01 46 01` | 32.6 |
| `6ba0` | `01 fb 01` | 50.7 |
| `6f9e` | `01 f3 01` | 49.9 |
| `709e` | `01 26 02` | 55.0 |
| `70a0` | `01 80 02` | 64.0 |
| `71a0` | `01 6d 02` | 62.1 |
| `72a0` | `01 03 02` | 51.5 |
| `73a0` | `01 00 00` | 0.0 |

During the first batch, HA reported dome 49.9 °C, target 55.0 °C, high 15.4 °C and low
15.5 °C. During the second batch, dome 49.8 °C, target 55.0 °C, high 15.5 °C, low 15.4
°C. These readings were not simultaneous across all batches. Averages, filtered
temperatures, regulation thresholds and effective setpoints are hypotheses only. The
intermediate values 32.6 °C are particularly interesting for estimating stored heat, but
two matching values at one instant do not establish that either is a tank-average
temperature.

The [Developer implementation](../docs/developer.md#experimental-aquanext-measurements) exposes these unknown values as
`unknown_<wire-register>`, retaining the candidate temperature interpretation and scale
in documentation; the temperature candidates use tenths of a degree without implying
validated physical semantics. Use neutral names even where a single measurement matches
an established sensor. Track `63a0` separately as the app-temperature candidate, and
track `68a0`, `62a0`, `6d13`, `d140`. Add the read method to the name only if necessary
to disambiguate distinct measurements. Avoid assuming that a zero value means a register
is unsupported.

External source: [FransO's dynamic measurements,
2025-04-28](https://community.home-assistant.io/t/ariston-group-integration-via-ebusd/738887/266);
[FransO's scan and adjacent
discussion](https://community.home-assistant.io/t/ariston-group-integration-via-ebusd/738887?page=14).
The adjacent Rincewind01 post, as reported by the snapshot, proposes counter/duration
interpretations. The `63a0` app-temperature identification is external evidence, not
independent validation against an AquaNext cloud account.

## Other cumulative/variable registers

### `xxaf` family

| Register | Raw response | Initial uint16 |
|---|---|---:|
| `40af` | `01 00 00` | 0 |
| `41af` | `01 07 0d` | 3335 |
| `42af` | `01 62 06` | 1634 |
| `44af` | `01 7a 01` | 378 |

Community observations associate `41af`/`42af` with heat runs, and propose duration
meanings for `40af`/`44af`. Actual units, reset behavior and monotonicity remain open;
the external time series includes changing/nonmonotonic values. Do not expose them as
confirmed lifetime counters. Implemented Developer instrumentation uses neutral names; compare after normal heating. `43af` was reported externally but not read in this
test series.

### `xxd8` family

| Pair | Low response | High response | Initial uint32 |
|---|---|---|---:|
| `44d8/45d8` | `01 0b 16` | `01 00 00` | 5643 |
| `46d8/47d8` | `01 c5 02` | `01 00 00` | 709 |
| `4cd8/4dd8` | `01 76 02` | `01 00 00` | 630 |
| `4ed8/4fd8` | `01 48 08` | `01 00 00` | 2120 |
| `52d8/53d8` | `01 e4 07` | `01 00 00` | 2020 |
| `54d8/55d8` | `01 67 08` | `01 00 00` | 2151 |
| `56d8/57d8` | `01 71 ac` | `01 00 00` | 44145 |

No exact additive relation was found. All high words are zero; pairing as uint32 is a
candidate based on the register family, not yet demonstrated by rollover. The final
value might represent a duration. Implemented Developer names: `unknown_44d8_45d8`, etc. No
unit or state class implying a confirmed lifetime count until qualified.

Manufacturer's [BridgeNet addendum, page
5](https://www.manualslib.fr/manual/743010/Ariston-Thermo-Bus-Bridgenet.html?page=5)
documents HPWH statistics at `33.6.0`–`33.6.6`: heat-pump and heater operating times,
starts/cycles for each source and total operating time, with displayed scaling in tens
of hours/cycles. This is a semantic reference, but not a mapping to the seven pairs
above.

## Negative results and deferred cross-device leads

The unit was powered on but idle (no heating) during the Nimbus diagnostic batch. The
following returned explicit `00` via `2000`/`7c`:

| Group | Registers | Candidate meanings from other devices |
|---|---|---|
| Nimbus diagnostics | `cb46`, `6e4f`, `704f`, `ca46`, `c94b` | Compressor frequency, fan speed, expansion valve, HP phase, general state |
| Other flags | `15f3`, `d3f2`, `db46`, `d746` | Unknown flags/states; effective target selection |
| Velis-derived | `d946`, `5e47` | Unknown potential indicator; remaining heat time |
| Duration counters | `40d1`, `56d1`, `47d1` | HP/DHW/defrost duration |

`0f20` returned `00` via `2000`/`7c`; `2001`/`fe` yielded no decoded response. It was
reported in a Nuos `2020` broadcast with power, antibacterial and scheduling flags;
local presence/meaning must be verified against captures. It is not a confirmed local
boolean. Unsupported at idle does not prove unsupported in every operating state, but
repeated blind tests are not a priority.

Unqualified candidates remaining from earlier research notes: `7c4f` (power), `714f`
(current), `6c4f`/`6d4f` (pressures), `d34b`/`c44b` (Velis antibacterial/heating flags),
`c446` (modulation), `4013` (fan speed), `762d` (PV delta), `ca46` and related composite
reads. Cross-device sources: [wrongisthenewright
CSV](https://github.com/wrongisthenewright/ebusd-configuration-ariston-bridgenet/blob/main/ariston.csv),
[andrei-marinache Velis reverse
engineering](https://github.com/andrei-marinache/ariston-esp32/blob/master/DEBUG.md),
[kredow boiler protocol](https://github.com/kredow/ariston-ebus-prococol). These are
leads, not AquaNext register definitions. No need to implement or test them now.

Avoid unqualified discovery/reset transactions: earlier project notes identify `203b` as
disruptive on other devices. Do not confuse register scanning with safe, validated
application-level reads.

## Remaining hot-water availability

This remains the principal unsolved user-facing feature: usable hot water, remaining
thermal energy, or remaining showers, rather than lifetime electrical consumption.

### External evidence reported in the snapshot

- The official [BridgeNet HPWH addendum, page 5](https://www.manualslib.fr/manual/743010/Ariston-Thermo-Bus-Bridgenet.html?page=5) explicitly lists `33.7.1` (estimated remaining showers) and `33.7.3` (remaining heating time). It also lists internal and required temperatures (`33.8.0`–`33.8.4`), superheat (`33.9.5`), general/HP/heating-source states (`33.10.*`), compressor frequency/fan/valve (`33.11.*`), error history (`33.12.0`). This is strong evidence for the capability in the product family, not proof that the same interface exists on this exact firmware.
- [Ariston Nuos user manual](https://www.manualslib.com/manual/2247540/Ariston-Nuos.html?page=83): a shower is defined as 40 L at 40 °C. [Nuos Split Inverter Wi-Fi manual](https://www.manualslib.fr/manual/1133581/Ariston-Nuos-Split-Inverter-Wi-Fi-150.html?page=36) documents an available-shower indicator. Whether the AquaNext computes the same numeric quantity, and where the calculation runs, remains unknown.
- [Actual Nuos-type API response, issue #487](https://github.com/fustom/ariston-remotethermo-home-assistant-v3/issues/487), August 2026, on a Nuos Plus S2 110 L classified as NuosSplit model 7: `/api/v2/velis/slpPlantData/<GW_ID>` returns water temperature, normal/reduced targets, process target, operating mode, boost, HP state and HEM flags. The example contains no remaining-shower or thermal-reserve field. This is a specific device response, not an exhaustive audit of the API. Earlier library inspection found the NuosSplit model unlike Velis does not declare `avShw`. The `plantSettings` example includes `SlpHeatingRate` but does not demonstrate a remaining-time estimate. Newer [ariston-net-api fork](https://pypi.org/project/ariston-net-api/) supports Nuos Split; no direct mapping to the desired local register has been established.
- [TheoLeCalvar gateway reverse engineering](https://github.com/TheoLeCalvar/ariston-gateway-local-control) demonstrates a gateway `Menu/Par` resource addressing menu-coded parameters. A possible identifier to investigate is `T_33.7.1` (and `T_33.7.3`); neither identifier has been observed or tested on AquaNext. Even a successful gateway query would not by itself reveal the wire register unless correlated with bus traffic.
- [Ariston NET Pro](https://www.ariston.com/fr-fr/services-pour-les-professionnels/tutoring-ariston-net-pro) provides remote professional diagnostics and parameter monitoring; no public authenticated API response containing AquaNext shower count or thermal reserve was found. Access to an authorized compatible installation would be needed to test the professional channel directly.
- [Ariston patent EP3662210B1](https://patents.google.com/patent/EP3662210B1/en) was identified in prior research as a potential thermal-estimation reference. It does not establish the installed AquaNext firmware algorithm.

### Other archived investigation avenues

Prior research identified Android app candidates Aqua Ariston NET
(`com.remotethermo.velis`), Ariston NET (`com.remotethermo.aristonnet`), Expert Service
(`com.aristongroup.expert`) and Quick-Fix (`com.ariston.troubleshooting`). App binaries
and embedded firmware have not been analyzed. Gateway deployment/firmware channels and
service portals may yield identifiers or tables, but no usable firmware image or direct
mapping has been obtained. Earlier JANUS IV hardware and spare-part comparisons
suggested shared Nuos/AquaNext platform components; verify exact product part references
before claiming interoperability. The [Nuos Plus
presentation](https://www.cvbeltrame.it/wp-content/uploads/2020/11/presentazione-nuovo-nuos-plus-wifi.pdf)
retains this external lead; exact part references are not supplied.

Tank instrumentation notes: the two low-reading temperature channels do not necessarily
represent well-separated water layers. Previous parts-list inspection suggested a dual
lower probe and a separate upper probe; the exact spatial sensing and estimation
algorithm are not independently validated. Avoid interpreting `60a0`/`61a0` as tank
average solely from their intermediate values. The candidate lifetime electrical energy
counters cannot directly determine current stored thermal energy.

**Decision:** archive the professional-API/app/firmware leads rather than spend more
time on speculative reverse engineering. Reopen if a concrete menu-to-wire mapping, a
compatible authorized gateway trace, or an actionable external discovery becomes
available. Historical correlation of the already acquired temperature candidates is the
low-cost next avenue. An independently derived hot-water estimate, if pursued later,
must be clearly distinguished from a native device value and calibrated against real
draws.

## Qualification boundaries

The snapshot's proposed grouped checks remain future owner-maintained work:
use an ordinary heating cycle for energy/AF/D8 deltas and, when convenient,
remaining P29 register correlation during compressor operation; the existing
P25/P26 mapping now has the linked owner IHM/HA observation. For P32, an explicitly
authorized IHM change from 30 to 29 days (if supported), rereading `49ac`, `4aac`,
`42ae`, `49ae` and `d140`, then restoring 30 would distinguish candidate roles;
allow for delayed changes. P6/P12 checks can share a convenient IHM visit.

Schedule qualification would temporarily switch common-day to individual-day
mode, vary one known day, observe `2051`/`2050` and restore the original schedule.
Day-name and complete-block semantics must precede schedule writes. These are
validation criteria, not authorization or instructions to run trials now.
Ordinary Developer histories can qualify the temperature and counter candidates;
there is no need to exhaust the speculative register list.

Implementation priorities belong in [TODO](../TODO.md#research-implementation-and-qualification).
The [Developer guide](../docs/developer.md#profile-free-research-and-periodic-measurements)
describes how future sampled entities reuse the generic reader/cache. These
research criteria do not change any acquisition allowlist, interval or load policy.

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

No spontaneous clock cadence or trigger was established in these early captures. The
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

Do not invent an active clock query from a broadcast definition. An outgoing
`2070` echo or successful send cannot confirm adoption. The initial
[authorized trial](hardware-validation.md#clock-write-validation) obtained matching
broadcasts after the confirmation timeout. Later [API and automatic-sync trials](hardware-validation.md#api-and-automatic-clock-confirmation-16-december-2026)
reached firmware `confirmed` with matching independent broadcasts and owner IHM
checks. The [corrected-publication observation](hardware-validation.md#corrected-publication-and-standard-acquisition)
also measured roughly twenty-second passive clock intervals on this installation;
this supersedes the earlier lack of local cadence evidence, without establishing
a universal or boot-time period. The current default-off synchronization control
and its freshness rules are described in [entities](../docs/entities.md#control-exposure-policy).
The local CSV's six-byte VTM + HDA encoder must not gain Nimbus's seventh byte
without Aquanext-specific evidence.
