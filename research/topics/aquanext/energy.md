# Aquanext electrical energy

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../docs/entities.md).

## Native energy total research

The [owner's U7.1 TOTAL reading](README.md#user-menu) was 4232 kWh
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
[weekly-schedule analysis](schedule.md#weekly-schedule) concerns `2051`, not energy. No
energy semantics are established for `2038` or `2050`. Private source:
`captures/raw/energy-total-ihm-20261216-01.jsonl`.

## Native lifetime energy candidates

The 16 December findings below consolidate the owner-supplied research snapshot; see
[provenance and reconciliation](../../sources.md#december-2026-consolidation). They record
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
[the total and two neutral diagnostic subcounters](../../../docs/entities.md#energy-counters),
without assigning either component to a heating source. The implementation uses
explicit paired reads; the earlier individual-word observations do not establish
their behavior. A later [post-OTA observation](#standard-da-energy-acquisition-after-ota)
qualifies initial paired acquisition and API publication on this installation. Differential calibration and lifetime/reset behavior
remain open; no new observation or experiment is implied by implementing entities.
Raw counts are preserved for research.

### Earlier unsuccessful energy leads

The unavailable `xxd9` family, including `52d9/53d9`, remains distinct from DA.
The [earlier energy search](#native-energy-total-research) retains exact D9 attempts and
`712b`/`7e2b` values, bounds and raw responses. Neither latter value is established as
energy; similar values occur on other BridgeNet products and `712b` could be a legacy
time-based setting. The negative duration-register results are in the [cross-device
batch](measurements.md#negative-results-and-deferred-cross-device-leads).

## Standard DA energy acquisition after OTA

After owner-authorized encrypted OTA of revision `f68e983` (version 0.1.0), a
126.6-second API observation on the same Aquanext recorded all three normal
`2000` pair requests to `7c`: `40da41da`, `52da53da` and `54da55da`. The encrypted
API reconnected and published Total energy **4233.300 kWh**, Energy counter 1
**2539.800 kWh** and Energy counter 2 **1693.500 kWh** (rounded from API floats).
The published values preserve the additive relation at this precision.

Normal acquisition was active with research/read and write sessions closed;
the observer requested only firmware statistics, not device reads or writes.
Observed diagnostics showed no CRC errors, failed transactions, transport wedge,
address conflict, cache saturation or dropped export events. Free heap was about
274 kB and the largest free block 253,952 bytes. The local private observation
summary is `.esphome/energy-ota-check.json`; no capture excerpt is published.

This establishes initial paired acquisition and native API publication on this
installation. It does not qualify every five-minute cycle, carry/reset behavior,
physical energy calibration, the U7.1 display at this new reading, or assignment
of the two subcounters. The earlier individual-word evidence and differential
qualification criteria remain in [energy research](#native-lifetime-energy-candidates).


## Evidence currently awaited

The owner initially deferred further energy qualification until at least one
complete day of ordinary acquisition was available. The later
[ordinary-use series](#ordinary-use-time-series-2230-december-2026) supplies several
days and heating-source transitions, but no independent electrical-meter series
or naturally occurring antibacterial cycle. Those comparisons remain needed for
differential calibration. The owner's expectation that an antibacterial cycle
uses resistance is not independent electrical evidence or a DA assignment.
No cycle is to be forced for this qualification.


## Boost energy observation (17 December 2026)

Owner-reported Home Assistant values during a manual Boost trial:

| Reading | Total energy (kWh) | Counter 1 (kWh) | Counter 2 (kWh) |
|---|---:|---:|---:|
| Before activation, 14:12 local | 4235.550 | 2542.050 | 1693.500 |
| Subsequent reading after gateway restart | 4237.050 | 2542.050 | 1695.000 |
| Difference | +1.500 | 0.000 | +1.500 |

Current heating mode immediately indicated heat pump plus elements 1 and 2, and
the owner confirmed the resistance indication on the heater IHM. These deltas
support an association of counter 2 with resistance use. The initial entities
had not refreshed for more than fifteen minutes when checked after five minutes
of Boost; the owner restarted the gateway to obtain the subsequent values.
Consequently the 1.500 kWh cannot be assigned precisely to the five-minute Boost
window or used as a power measurement. Counter 1 remaining unchanged does not
establish zero compressor consumption. Counter update granularity, latency and
the attribution of both subtotals still need ordinary-use comparison.

## Ordinary-use time series (22–30 December 2026)

The [owner's long log](acquisition.md#long-log-acquisition-observation-2130-december-2026)
provides five complete published Heat pump intervals after OTA, totaling about
18.74 hours. Total energy rises from 4247.700 to 4256.250 kWh; counter 1 rises
from 2549.700 to 2558.250 kWh, while counter 2 has one initial publication at
1698.000 kWh and no subsequent change publication. The total and counter 1 each
advance nineteen times by exactly 0.450 kWh. At the endpoint,
4256.250 = 2558.250 + 1698.000. The post-OTA publisher emits these entities on
change, so repeated unchanged reports are not expected.

These observations strengthen counter 1's association with heat-pump consumption,
complementing the earlier Boost association for counter 2. They also reveal
0.450 kWh steps in this series: the exposed /360 conversion must not imply a
physically observed 0.00278 kWh update resolution. The three pairs are acquired
separately, and their change publications can differ by one polling round;
temporary unequal sums do not by themselves establish counter corruption.
There is no independent electrical-meter series, simultaneous IHM total, positive
resistance interval or antibacterial cycle here. Source assignment, differential
calibration and reset/carry behavior therefore remain qualified as candidates;
the neutral counter entity names are retained.
