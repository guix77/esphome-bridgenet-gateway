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
| `49ac`, `4aac`, `42ae`, `49ae` | all `01 1e 00` = 30 | Candidates P32 antibacterial interval; units/roles not established individually |
| `68a0` | `01 22 00` = 3.4 °C | Candidate P29 superheat |
| `63a0` | `01 f5 01` = 50.1 °C | App temperature on external Nuos Split; matched local dome at this reading; expose separately |
| `62a0` | `01 00 00` = 0 | Unknown; Nuos Split reports bit 15 during heating |
| `6d13` | `01 d9 00` = 21.7 °C | Unknown temperature candidate |
| `d140` | `01 37` = 55 | Unknown byte; potential configuration-change counter |

Existing P4/P5/P7–P10, P16 and P21–P28 register correspondences remain in the [owner IHM
inventory](README.md#owner-ihm-inventory). P25/P26 ordering was disputed
in external sources. The [owner's 16 December heating observation](#p25p26-owner-ihm-and-ha-correlation-16-december-2026)
correlates P25/`6613` and P26/`6c13` between IHM and HA, supporting the existing
reference order. P29's displayed value matched their difference, but no
simultaneous `68a0` reading was supplied, so its mapping remains unconfirmed.
P29's recorded IHM value of 5 °C and the later 3.4 °C candidate are separate
observations, not a simultaneous match. P3 antibacterial setpoint has [independent
write/IHM evidence](controls.md#antibacterial-temperature-write-validation).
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

## P25/P26 owner IHM and HA correlation (16 December 2026)

At **16:31 on 16 December 2026**, during a heat-pump heating run reported to have
started at **15:45**, the owner supplied simultaneous heater IHM and HA readings:

| Installer entry | Existing register | IHM | HA |
|---|---|---:|---:|
| P25 T EVAP | `6613` | 4 °C | 4 °C |
| P26 T SUCT | `6c13` | 12 °C | 12 °C |
| P29 T SH | `68a0` remains a candidate | 8 °C | Not supplied |

This owner-reported comparison confirms the existing P25/`6613` and P26/`6c13`
assignments under the observed heating conditions. P29 is consistent with the
12 − 4 = 8 °C difference, but no simultaneous `68a0` bus reading was supplied;
its register mapping is not confirmed. This is IHM/HA evidence supplied by the
owner, not a new observer read, capture or physical sensor measurement. Earlier
idle readings and the P29 inventory remain separate observations.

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
