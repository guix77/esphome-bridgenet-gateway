# Aquanext measurements and register candidates

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../docs/entities.md).

## Installer parameters and temperature candidates

The original local note records one `2000` read per register for `63a0`,
`68a0`, `738e` and `6e8b`; these are snapshots, not differential tests.

| Register(s) | Local raw/value | Status |
|---|---|---|
| `738e` | `01 f4 01` = 50.0 °C | Strong match P6 I-M TMIN |
| `6e8b` | `01 6c 02` = 62.0 °C | Strong match P12 PV TSET |
| `49ac`, `4aac`, `42ae`, `49ae` | all `01 1e 00` = 30 | Initial P32 candidates; [later IHM change](#p32-owner-ihm-change-17-december-2026) found no direct match |
| `68a0` | `01 22 00` = 3.4 °C | Unknown; [later simultaneous comparisons](#owner-ihmha-comparisons-17-december-2026) rule out a direct P29 match |
| `63a0` | `01 f5 01` = 50.1 °C | App temperature on external Nuos Split; matched local dome at this reading; expose separately |
| `62a0` | `01 00 00` = 0 | Unknown; Nuos Split reports bit 15 during heating |
| `6d13` | `01 d9 00` = 21.7 °C | Unknown temperature candidate |
| `d140` | `01 37` = 55 | Unknown byte; potential configuration-change counter |

P4/P5/P7–P10, P16 and P21–P28 register correspondences are indexed in the
[register inventory](registers.md); original menu readings remain in the
[owner IHM inventory](README.md#owner-ihm-inventory). P25/P26 ordering was disputed
in external sources. The [owner's 16 December heating observation](#p25p26-owner-ihm-and-ha-correlation-16-december-2026)
correlates P25/`6613` and P26/`6c13` between IHM and HA, supporting the existing
reference order. P29's displayed value matched their difference. The [17 December comparisons](#owner-ihmha-comparisons-17-december-2026)
further support that hypothesis and rule out `68a0` as a direct P29 match; its
physical meaning remains unknown. P3 antibacterial setpoint has [independent
write/IHM evidence](controls.md#antibacterial-temperature-write-validation).
P6/P12 are implemented as Standard read-only installer diagnostics; the snapshot
matches above and the later owner IHM comparisons remain correlation evidence,
not differential validation.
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

The [Developer implementation](../../../docs/developer.md#experimental-aquanext-measurements) exposes these unknown values as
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
confirmed lifetime counters. Implemented Developer instrumentation uses neutral names; compare after normal heating.

On 17 December 2026, a bounded `2000`/`7c` read of `43af` returned
availability `01` and uint16 value **3148**. This establishes readability, not
units or counter semantics. No write was sent; the session was closed and normal
acquisition restored.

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
candidate based on the register family, not yet demonstrated by rollover. The later
[operating-hour interpretation](#operating-hour-interpretation) assigns two pairs;
the other pairs retain neutral Developer names and no confirmed unit or lifetime
state class.

Manufacturer's [BridgeNet addendum, page
5](https://www.manualslib.fr/manual/743010/Ariston-Thermo-Bus-Bridgenet.html?page=5)
documents HPWH statistics at `33.6.0`–`33.6.6`: heat-pump and heater operating times,
starts/cycles for each source and total operating time, with displayed scaling in tens
of hours/cycles. This is a semantic reference, but not a mapping to the seven pairs
above.

### Ordinary-use counter comparison (22–30 December 2026)

The [owner's long log](acquisition.md#long-log-acquisition-observation-2130-december-2026)
contains five complete published heat-pump cycles after OTA and an intervening
Holidays period. Experimental entities republish cached values every minute;
their underlying reads are slower and not simultaneous. The changes below are
first-to-last published values after the reboot, not exact event timestamps.

| Register / pair | First → last | Interpretation supported by this series |
|---|---:|---|
| `44d8/45d8` | 5666 → 5685 (+19) | Heat pump operating hours: increments occur around heating, totaling roughly the 18.74 published heating hours |
| `46d8/47d8` | 712 → 712 | No positive variation; source/units remain unresolved |
| `4cd8/4dd8` | 630 → 630 | No positive variation; source/units remain unresolved |
| `4ed8/4fd8` | 2128 → 2133 (+5) | Cycle/start candidate, one increment observed around each heating interval |
| `52d8/53d8` | 2028 → 2033 (+5) | Cycle/start candidate, one increment observed around each heating interval |
| `54d8/55d8` | 2161 → 2166 (+5) | Cycle/start candidate, one increment observed around each heating interval |
| `56d8/57d8` | 44284 → 44484 (+200) | Powered-on hours over about 202 hours; advances through Holidays and idle days |
| `41af` / `42af` | 3198 → 3208 / 1649 → 1659 | Each advances by two around every complete heating cycle; a one-count-per-start interpretation is not established |
| `40af` | 0 → 0 | No positive variation |
| `44af` | 1425 → 3328 | Advances on idle Holidays days too; not a direct heat-pump-only running-duration counter |

These are correlations, not a complete statistics-menu mapping. Different D8
cycle candidates remain distinguishable despite equal deltas; the small initial
offsets between them do not justify merging their meanings. Hourly sampling and
delayed device updates limit cycle-boundary alignment. No resistance-only or
antibacterial interval identifies the stationary counters, and all observed D8
high words remain zero where frame-level data is available. Except for the two
owner-accepted operating-hour interpretations below, preserve neutral Developer
names and avoid assigning confirmed units. No lifetime state class is established.

During the same series, `4aac` and `49ae` vary with heating while `49ac` and
`42ae` stay at 30; `62a0` is often nonzero during heating and zero when idle.
This narrows their operating-state associations without qualifying flags, a
signed numeric scale or P32 semantics. `63a0`, `6f9e` and dome readings often
coincide but diverge during transients; staggered cached publications cannot
establish that these IDs represent one physical sensor. No new temperature
position, remaining-shower count or P29 register is identified.

### Operating-hour interpretation

After reviewing this time series, the owner reported taking possession of the
house on 29 October 2021 with everything new, including the installation under
study. This is owner-reported context, not an independently recorded commissioning
or first-power-on timestamp. At matching times of day, 29 October 2021 to
30 December 2026 spans 1,888 days, or 45,312 hours. The final `56d8/57d8` value
of 44,484 hours is about 98.2% of that span, a difference of roughly 34.5 days.
Together with progression during the idle Holidays interval, this strongly
supports cumulative powered-on hours. Power interruptions or a different
counting start could explain the difference; neither was independently observed.

The final `44d8/45d8` value of 5,685 hours is 236 days and 21 hours of cumulative
operation. Its heating-related progression supports heat-pump operating hours.
Relative to 44,484 powered-on hours, this is about 12.8% operating time, or about
three hours per day over the owner's reported period. These absolute magnitudes
are consistency checks, not independent measurements of compressor operation.

The owner accepted the names Heat pump operating hours and Powered-on hours
for these two existing Developer sensors. Publication metadata is documented in
the [Developer reference](../../../docs/developer.md#experimental-aquanext-measurements).
The assignments remain interpretations supported by the time series and owner
context; no statistics-menu read-back, rollover, factory-reset behavior or
uninterrupted retention since commissioning has been established. No lifetime
statistics state class is assigned and no new hardware trial is required for
this accepted naming change.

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

The later [long log](acquisition.md#long-log-acquisition-observation-2130-december-2026)
does establish local broadcast presence: 28 firmware frame callbacks contain
`0f20` with a zero byte in composite `2020` announcements. This supersedes the
earlier absence of local broadcast evidence, without identifying its meaning or
establishing an active read method.

Unqualified candidates remaining from earlier research notes: `7c4f` (power), `714f`
(current), `6c4f`/`6d4f` (pressures), `d34b`/`c44b` (Velis antibacterial/heating flags),
`c446` (modulation), `4013` (fan speed), `762d` (PV delta), `ca46` and related composite
reads. Cross-device sources: [wrongisthenewright
CSV](https://github.com/wrongisthenewright/ebusd-configuration-ariston-bridgenet/blob/main/ariston.csv),
[andrei-marinache Velis reverse
engineering](https://github.com/andrei-marinache/ariston-esp32/blob/master/DEBUG.md),
[kredow boiler protocol](https://github.com/kredow/ariston-ebus-prococol). These are
leads, not AquaNext register definitions.

Bounded cross-device follow-ups on 17–18 December 2026 produced these
additional negative results. Empty `2001` replies were reported as
`truncated_value`; no value or unit can be inferred from them.

| IDs | `2000`/`7c` | `2001`/`7c` | Broadcast `2001`/`fe` |
|---|---|---|---|
| `7c4f`, `714f`, `6c4f`, `6d4f`, `d34b`, `c44b`, `c446`, `4013`, `762d` | Mask `00` | Empty | No matching candidate |
| `6e4f`, `704f`, `ca46`, `c94b`, `d946`, `40d1`, `56d1`, `47d1` | See earlier batch above | Empty | No matching candidate |
| `d746`, `15f3`, `d3f2`, `db46` | Mask `00` in earlier batch | Empty | Candidates below |
| `5e47`, `cb46` | Mask `00` | Empty | No matching candidate |

| Broadcast candidate ID | Value | Min | Max |
|---|---:|---:|---:|
| `d746` | 1 | 0 | 255 |
| `15f3` | 0 | 0 | 1 |
| `d3f2` | 0 | 0 | 255 |
| `db46` | 170 | 0 | 255 |

Matching broadcasts do not prove causality or the hypothesized meanings.
Repeated `d946`/`5e47` reads on 18 December returned no value; no shower-count
or remaining-time interpretation was established. Sessions were closed and normal
acquisition restored; no write, discovery scan or reset was sent. These results
do not establish availability in every operating state.

The [Velis ESPHome decoder](https://github.com/andrei-marinache/ariston-esp32/blob/14578b2af893a0ad0928f77b1282e0b4356902e4/ariston-esp32.yaml#L124)
uses positional UART telemetry without a `2000` availability mask. Its panel and
water-temperature interpretations do not establish Aquanext register meanings
or a topology requirement.

Avoid unqualified discovery/reset transactions: earlier project notes identify `203b` as
disruptive on other devices. Do not confuse register scanning with safe, validated
application-level reads.

## P25/P26 owner IHM and HA correlation (16 December 2026)

At **16:31 on 16 December 2026**, during a heat-pump heating run reported to have
started at **15:45**, the owner supplied simultaneous heater IHM and HA readings:

| Installer entry | Existing register | IHM | HA |
|---|---|---:|---:|
| P25 T EVAP | `6613` | 4 °C | 4 °C |
| P26 T SUCT | `6c13` | 12 °C | 12 °C |
| P29 T SH | Unconfirmed (`68a0` was a candidate at that date) | 8 °C | Not supplied |

This owner-reported comparison confirms the existing P25/`6613` and P26/`6c13`
assignments under the observed heating conditions. P29 is consistent with the
12 − 4 = 8 °C difference, but no simultaneous `68a0` bus reading was supplied;
its register mapping is not confirmed. This is IHM/HA evidence supplied by the
owner, not a new observer read, capture or physical sensor measurement. Earlier
idle readings and the P29 inventory remain separate observations.

## Owner IHM/HA comparisons (17 December 2026)

The owner reported another confirmation of P25 evaporation / `6613` and P26
suction / `6c13` during normal heating. Successive paired P29 IHM and HA
`unknown_68a0` readings were:

| Observation | P29 IHM | HA `68a0` |
|---|---:|---:|
| 1 | 5 °C | 3.7 °C |
| 2 | 4 °C | 3.7 °C |
| 3 | 6 °C | 3.7 °C |
| 4 | 9 °C | 3.7 °C |

The last reported IHM readings, after a gateway restart, were P25 = 1 °C,
P26 = 10 °C and P29 = 9 °C. These observations rule out `68a0` as a direct
correspondence of P29; retain its unknown status. P29 is consistent with
calculated refrigerant superheat P26 − P25 (10 − 1 = 9 °C here), also consistent
with the previous day's comparison. This remains a hypothesis, without a new
calculated entity or an identified P29 register.

The owner also reported P6 = 50 °C and P12 = 62 °C on the IHM, consistent with
`738e` and `6e8b`, respectively. These corroborate the existing assignments at
those values; no differential parameter validation is established.

Source: owner-supplied IHM/HA observations on 17 December 2026, not an independently
replayed bus capture. Exact observation times and installed source revision were
not supplied for these comparisons. The reported restart was of the gateway,
not the Aquanext equipment.

## P32 owner IHM change (17 December 2026)

The owner changed P32 antibacterial frequency on the IHM from 30 to 20 days and
reported the following register readings:

| Register | Initial | After IHM change | After gateway restart |
|---|---:|---:|---:|
| `49ac` | 30 | 30 | 30 |
| `4aac` | 30 | 0 | 0 |
| `42ae` | 30 | 30 | 30 |
| `49ae` | 30 | 30 | 0 |
| `d140` | 55 | 57 | 58 |

No direct P32 correspondence was identified. In particular, none of these
reported readings follows the displayed 30 → 20 days change directly. Zeroes do
not establish absence of support or a particular role. The changes in `d140`
do not establish a configuration-change counter, and the post-restart values do
not establish a device reset or causal effect of the gateway restart.

P32 was restored to 30 days on the IHM. This is owner-reported evidence; raw bytes,
exact timings, acquisition freshness and installed revision were not supplied.
A passive observation of a further manual IHM change is still needed to inspect
writes and possible encoded values; no register mapping or encoding is inferred
from this table.

## P32 passive IHM trial (17 December 2026)

The owner activated the installer menu, navigated to P32, changed it and
returned to the home screen. The requested sequence was 30 → 20 → 30 days.
A 180-second UART capture was collected by a listening API client. Normal
acquisition was initially running, so the bus was not strictly passive. No new
research read or write was initiated by the collector. The owner later clarified that restoration to 30 days probably had not been
performed during this first capture. Individual edit timestamps were not supplied.

RX replay yielded 88 CRC-valid telegrams and one noise item. Reanalysis found a
strong P32 lead in `712b`, missed in the initial interpretation:

| RX completion time (UTC) | Command / register | Observation |
|---|---|---|
| 12:43:30.901 | `2001 / 712b` | IHM-side limits request (`77` → `fe`) |
| 12:43:30.920 | `200e / 712b` | LE value/min/max = 28860 / 1440 / 28860 |
| 12:43:33.154 | `2020 / 712b` | Value bytes `80 70`, LE uint16 = 28800 |

**28800 minutes is exactly 20 days**, making `712b` a strong candidate for P32
with minute encoding. The single-value `2020` broadcast is consistent with the
manual edit. Its broadcast destination does not rule out a setting update.
The preceding `200e` carries value and limits, rather than a single-value write.
The same initial `200e` value/limits occurs in earlier private captures and the
supplied reference, independently of this menu navigation.

The initial/maximum 28860 would mean 20 days plus one hour under that encoding,
while the minimum 1440 would mean one day. Thus the initial value does **not**
explain the reported 30-day IHM setting. No `712b` return to 43200 minutes
(30 days, LE `c0 a8`) or to the initial value was observed. A search of complete
RX telegram data for direct integer days, hours, minutes and seconds in LE/BE
1-, 2- and 4-byte forms found only the 20-day minute match. This does not exclude
other encodings. Exact P32 semantics, range and restoration remain unqualified;
no entity or write implementation is justified yet.

Later `6126` and `6226` traffic concerns known setpoints and is compatible with
returning to the home screen. It does not explain the earlier `712b` change.
No export sequence gap was recorded, but this does not prove lossless physical
capture. At 12:44:11, the gateway reported `transport_deadline_reboot_required`;
subsequent statistics show `wedged: true` and normal acquisition stopped. Passive
RX telegrams continued. No causal link to the P32 edit is established, and the
capture does not establish a current device fault.

Private source: `captures/raw/p32-passive-20261217-02.private.jsonl`, SHA-256
`e4ce353c23e779a1849d296bc9a1f64fad6e9cd2ad9980c55b86a5e0f5e1b8d1`.
No capture excerpt is published.

## P32 restoration capture (17 December 2026)

The owner reported restoring 30 days. The second 180-second capture contains
`200e/712b` with LE value/min/max 28800/1440/28860, followed at 12:49:24 UTC by
`2020/712b` with value 28860 (`bc 70`). This reverses the earlier observed
28860 → 28800 change. RX replay found 115 valid telegrams and no export gaps.

Joint reanalysis of both captures establishes the following owner-IHM/bus
correlation:

| Owner-reported P32 change | `712b` before (`200e` value) | `712b` after (`2020` value) |
|---|---|---|
| 30 → 20 days | `bc 70` = 28860 | `80 70` = 28800 |
| 20 → 30 days | `80 70` = 28800 | `bc 70` = 28860 |

The second limits response independently retains the first edit's resulting
value. Of the structurally decoded registers in these captures, only `712b`
changes its value during both operations; other decoded setpoints/states retain
their values. This makes `712b` the strongest P32 candidate. Repeated menu
navigation remains a possible confounder because individual edits were not
separately timestamped. No independent post-restoration limits response was
captured.

The minimum is 1440 and the maximum is 28860 in both limits responses. Exact
minute encoding fits the 20-day value and a one-day minimum, but fails for the
reported 30-day value: 28860 is 20 days plus one hour. LE 30-day minutes would be
`c0 a8`, absent from `712b` traffic. Byte reversal gives 32880 and 48240, which
also fail to represent 20 and 30 days directly in minutes. Packed decimal cannot
explain the `bc` byte. No single linear minute scale explains both values.

An upper-range sentinel or clamped/exported value could explain the maximum
28860, but neither mechanism is demonstrated. Two points also cannot establish
a custom conversion. Retain the empirical 20/30-day correlation and qualify the
encoding separately. No general days conversion or writable entity is justified.
Both original private capture hashes are unchanged. The restoration capture
also reports the existing wedged state with normal acquisition stopped; it is
not evidence of recovery.

Private source: `captures/raw/p32-restore-20261217-02.private.jsonl`, SHA-256
`8915a261eaefeb4185a25d5772995377f4e3db0043fcbdb9ba8cb9377d20abde`.
No capture excerpt is published.

## P32 multi-value qualification (17 December 2026)

The owner reported each manual IHM change separately while a listening API client
captured UART traffic. RX replay confirms the following `77` → `fe` `2020/712b`
updates, with subsequent `200e` value/limits observations confirming each of the
first five changed values before the next edit:

| RX completion time (approximately UTC) | Owner IHM days | Value bytes | LE uint16 |
|---|---:|---|---:|
| 12:55:28 | 1 | `a0 05` | 1440 |
| 12:55:40 | 2 | `40 0b` | 2880 |
| 12:55:49 | 5 | `20 1c` | 7200 |
| 12:56:02 | 10 | `40 38` | 14400 |
| 12:56:20 | 15 | `60 54` | 21600 |
| 12:56:39 | 30 (restored) | `bc 70` | 28860 |

Combined with the earlier 20-day observation (28800), these repeated changes
establish the local P32 mapping to `712b`. The owner further confirmed that the
IHM offers no settings between 20 and 30 days. Values through 20 days use minutes;
28860 is the observed code for 30 days, not a literal minute duration. The tested
points establish 1, 2, 5, 10, 15, 20 and 30 days. Other integer choices within
1–20 are inferred from the scale and owner-reported range rather than individually
tested. No real gateway write was performed or qualified.

The Standard diagnostic `Antibacterial interval` uses these semantics. The prior
qualification limits above describe the earlier evidence and are superseded by
this multi-value trial. General behavior of upper-range codes on other models
remains unknown.

The owner stopped the capture early. Replay found 118 valid telegrams, no export
gaps and no unfinished RX fragment. Private source:
`captures/raw/p32-multi-20261217-01.private.jsonl`, SHA-256
`41891e5d3c647076cfe071d4b7c2492d1440c4c77ad7db8b1c47f07ecd6200a8`.
No capture excerpt is published. Capture success alone does not qualify installed sensor publication.

After deployment, the owner confirmed that Home Assistant displayed
`Antibacterial interval` as 30 days on 17 December 2026. This is owner-reported
HA validation and closes the sensor task. Hourly timing was not independently
measured; no further timing qualification is required for this accepted feature.

## P6/P12 Standard acquisition after OTA

After owner-authorized encrypted OTA of revision `996dd89` (version 0.1.0), a
134.2-second encrypted API observation recorded the normal startup `2000` requests
`738e` and `6e8b`. P6 I-M TMIN published **50.0 °C** and P12 PV TSET **62.0 °C**.
Both were exposed as diagnostic sensors, disabled by default, with °C units and
one decimal place. These are native API metadata/state observations, not a new
HA frontend or IHM verification.

Normal acquisition was active; read/research and write sessions remained closed.
The observer requested only firmware statistics and sent no device read or write.
Observed CRC/failed-transaction counters were zero, with no transport wedge,
address conflict, cache saturation or dropped export events. Free heap was
274,264 bytes at its observed sample. The private local summary is
`.esphome/p6-p12-ota-check.json`; no capture excerpt is published.

This qualifies initial read-only acquisition and API publication on this
installation. It does not establish an hourly repetition, differential parameter
semantics or new physical/IHM validation. The earlier
[parameter snapshots](#installer-parameters-and-temperature-candidates)
remain distinct evidence.

## Tank volume read

On 15 December 2026, an owner-authorized individual `7c/2000` request for `4c2d`
returned `01 0e 01`: availability mask `01`, followed by little-endian `0x010e`
= 270 litres, matching P10 TANKVOL on the IHM. This establishes the read mapping;
no write was attempted. The native entity is an installer diagnostic, disabled
by default. This records the completed read, without repeating the experiment.

## Bounded grouped D8 read (17 December 2026)

An owner-authorized single `2000` request to `7c` for `52d8/53d8` completed
successfully with a full availability mask: low word 2021, high word 0, assembled
unsigned value 2021. The conditional two-single-read fallback was unnecessary.
This qualifies this pair's grouped response on this installation, not its units,
monotonicity, hourly acquisition or HA publication. The raw transaction path does
not populate the periodic acquisition cache.

The bounded read session was closed and normal acquisition restored; final
statistics showed both authorization windows closed, no wedge, zero failed
transactions and zero CRC errors. No write window was opened and no parameter
write, scan/reset, firmware build or OTA occurred. Private source:
`captures/raw/unknown-52d8-point-read-20261217T081653Z.jsonl`, SHA-256
`a29b20a196574da0f52a19cd6b72cc21ef1f1a82d627cc0835f33be746ece93c`.
No capture excerpt is published.
