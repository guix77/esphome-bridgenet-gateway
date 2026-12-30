# Aquanext register inventory

Concise protocol inventory for the locally studied **Chaffoteaux Aquanext Split
Inverter 270 L**, main-board software **03.01.02**, HMI **04.02.08**.
Results apply to this installation; they do not establish Nuos/Nimbus compatibility.
The linked topic records retain observations, attribution and experimental limits.

IDs are in **wire order** (`6313` means bytes `63 13`). Numeric words are
little-endian (LE). `i16 / 10` means a signed 16-bit value divided by ten.
`7c/2000` denotes destination/command; its availability mask is not numeric data.
`fe/2001` reads return value/min/max in a deferred `200e` broadcast.
`RX` means observation of existing device traffic, without an active request.

**Write:** ✓ validated; ~ probably possible; ? not tested; — not applicable
(measurement/diagnostic). ✓ is limited to the linked trial; ~ is an untested
installer-setting hypothesis. Read success and transport ACKs do not validate writes.

## Controls and operating states

| ID | Meaning / format | Read | Write | Evidence / limits |
|---|---|---|:---:|---|
| `0220` | Power, P33; byte 0/1 | `fe/2001` | ✓ | OFF/ON, read-back + IHM; [trial](controls.md#power-write-validation). Write `fe/200e`. |
| `6126` | Normal setpoint; i16 / 10 °C | `fe/2001` | ✓ | 55 → 54 → 55 °C read-back; reported limits 40–70 °C; [trial](controls.md#normal-setpoint-write-validation). Write `fe/200e`. |
| `6226` | Reduced setpoint; i16 / 10 °C | `fe/2001` | ✓ | 45 → 44 → 45 °C, independent read-back; [trial](controls.md#reduced-setpoint-write-validation). Write `fe/2020`. |
| `c028` | Schedule mode; byte 1=Schedule, 2=Always on | `fe/2001` | ✓ | 1 → 2 → 1 read-back; out-of-window behavior untested; [trial](controls.md#schedule-mode-write-validation). Write `fe/2020`. |
| `de89` | Heating mode; byte 0=Green, 1=Comfort, 2=Fast | `7c/2000` | ✓ | All three values, read-back and IHM; [trial](controls.md#heating-mode-write-validation). Write `7c/2020`. |
| `0c88` | Preheat; byte 0/1 | `7c/2000` | ✓ | OFF/ON/OFF, read-back and IHM; [trial](controls.md#preheat-write-validation). Write `7c/2020`. |
| `1a21` | Boost; byte 0/1 | `7c/2000` | ✓ | Sustained ON/OFF owner-confirmed at IHM; automatic ON confirmation unqualified; [trials](controls.md#boost-write-trial). Write `7c/2020`. |
| `0b20` | Antibacterial enablement, P2; byte 0/1 | `fe/2001` | ✓ | ON/OFF/ON, read-back and IHM; [trial](controls.md#antibacterial-enablement-write-validation). Write `fe/2020`. |
| `0b21` | Silent, P16/U8; byte 0/1 | `7c/2000` | ✓ | OFF/ON/OFF read-back, later IHM correlation; [bus trial](controls.md#silent-generic-register-trial), [IHM](controls.md#silent-haihm-correlation-17-december-2026). Write `7c/2020`. |
| `6147` | Current target temperature; i16 / 10 °C | RX `2010` | — | Passive cache and publication observed; [acquisition](acquisition.md#passive-cache-validation-stage-5). |
| `d69a` + `c29a` | Current heating state; reference composite | RX `2010` | — | Reception and owner heating-source indications; individual meanings unresolved; [controls](controls.md#aquanext-semantics-and-original-contract), [cycle observation](controls.md#antibacterial-cycle-observation). |

## Installer settings

P2, P16 and P33 are listed with the controls above. Menu observations, including
unmapped settings, remain in the [owner IHM inventory](README.md#owner-ihm-inventory).

| ID | Menu / meaning | Format | Read | Write | Evidence / limits |
|---|---|---|---|:---:|---|
| `7d26` | P3 T ANTB | i16 / 10 °C | `fe/2001` | ✓ | 64/65 °C read-back + IHM; reported limits 60–70 °C; [trial](controls.md#antibacterial-temperature-write-validation). Write `fe/200e`. |
| `6b2d` | P4 SET MAX | i16 / 10 °C | `7c/2000` | ~ | Reference mapping; [read acquisition](acquisition.md#standard-profile-and-coexistence), no differential menu trial. |
| `662d` | P5 SET MIN | i16 / 10 °C | `7c/2000` | ~ | Reference mapping; [read acquisition](acquisition.md#standard-profile-and-coexistence), no differential menu trial. |
| `738e` | P6 I-M TMIN | i16 / 10 °C | `7c/2000` | ~ | 50 °C matches IHM; no differential trial; [observations](measurements.md#owner-ihmha-comparisons-17-december-2026). |
| `692d` | P7 TMAX HP | i16 / 10 °C | `7c/2000` | ~ | Reference mapping; [read acquisition](acquisition.md#standard-profile-and-coexistence), no differential menu trial. |
| `672d` | P8 TMINAIR | i16 / 10 °C | `7c/2000` | ~ | Reference mapping; [read acquisition](acquisition.md#standard-profile-and-coexistence), no differential menu trial. |
| `6a2d` | P9 HYST HP | i16 / 10 °C | `7c/2000` | ~ | Reference mapping; [read acquisition](acquisition.md#standard-profile-and-coexistence), no differential menu trial. |
| `4c2d` | P10 TANKVOL | 16-bit LE, L | `7c/2000` | ~ | 270 L matches IHM; [read](measurements.md#tank-volume-read). |
| `6e8b` | P12 PV TSET | i16 / 10 °C | `7c/2000` | ~ | 62 °C matches IHM; no differential trial; [observations](measurements.md#owner-ihmha-comparisons-17-december-2026). |
| `712b` | P32 F ANTB | uint16 LE; minutes through 20 days, code 28860=30 days | `fe/2001`, RX `2020` | ~ | IHM/bus correlation at 1, 2, 5, 10, 15, 20, 30 days; [qualification](measurements.md#p32-multi-value-qualification-17-december-2026). |

## Temperatures

All rows use i16 / 10 °C and `7c/2000`; successful reads do not independently
identify physical sensor positions. The baseline meanings come from the
[supplied reference](../../../reference/ebusd/config/aquanext.csv), with
[acquisition evidence](acquisition.md#standard-profile-and-coexistence).

| ID | Reference meaning / menu | Write | Additional semantic evidence / limits |
|---|---|:---:|---|
| `6713` | Tank dome / P23 | — | Reference meaning; P22/P23 IHM numbering remains ambiguous. |
| `6313` | Upper tank / P22 | — | Reference meaning; P22/P23 IHM numbering remains ambiguous. |
| `6413` | Lower tank / P21 | — | Reference meaning; no differential sensor-position trial. |
| `6513` | Outdoor air / P24 | — | Reference meaning; no independent physical measurement. |
| `6613` | Refrigerant evaporation / P25 | — | Repeated owner IHM comparisons during heating; [correlation](measurements.md#p25p26-owner-ihm-and-ha-correlation-16-december-2026). |
| `6c13` | Refrigerant suction / P26 | — | Repeated owner IHM comparisons during heating; [correlation](measurements.md#owner-ihmha-comparisons-17-december-2026). |
| `7cfa` | Refrigerant condenser / P27 | — | Reference meaning; no differential menu trial. |
| `7bfa` | Refrigerant discharge / P28 | — | Reference meaning; no differential menu trial. |

## Energy

Reads: `7c/2000`. Each pair contains unsigned LE low/high words, assembled as
`low + 65536 * high`. The candidate conversion is `raw / 360` kWh (10 kJ/count).
Initial paired acquisition is observed; differential calibration, carry and reset
behavior remain unqualified. See [energy evidence](energy.md#native-lifetime-energy-candidates).

| IDs (low/high) | Interpretation | Write | Evidence / limits |
|---|---|:---:|---|
| `40da/41da` | Total electrical energy candidate, U7.1 | — | Numerical match to displayed whole-kWh index; exact sum of the two subtotals. |
| `52da/53da` | Energy subtotal 1 | — | Source assignment unverified. |
| `54da/55da` | Energy subtotal 2 | — | Boost deltas support resistance association; timing and attribution remain open; [owner observation](energy.md#boost-energy-observation-17-december-2026). |

The DA IDs were already present in [FransO's Nuos inventory](https://community.home-assistant.io/t/ariston-group-integration-via-ebusd/738887/279).
The numerical interpretation above derives from local Aquanext observations;
the Nimbus D9 counter mapping did not return values here.

## Structured commands

These are command payloads, not scalar register IDs.

| Command / payload | Meaning / format | Read | Write | Evidence / limits |
|---|---|---|:---:|---|
| `2070` | Clock; minute, hour, day, month, weekday, year−2000 | RX `77` → `fe` | ✓ | Six-byte write to `fe`; independent device broadcasts and owner IHM checks; [trial](clock.md#api-and-automatic-clock-confirmation-16-december-2026). Physical DST transition untested. |
| `2071` | Holidays; state, minute, hour, day, month, year−2000, flag | RX `77` → `fe` | ✓ | Write `fe`: state 3, flag 0; stop `00 ff ff ff ff ff ff`. Independent broadcast + IHM; flag/latency unqualified; [trial](holidays.md#local-holiday-preparation-and-explicit-programming-16-december-2026). |
| `2051` | Weekly schedule; 14 bytes, day/half-day header, `07`, half-hour nibbles | RX `77` → `fe` | ✓ | Write `fe`: morning start 11:00 → 11:30 → 11:00, Sunday/Saturday IHM-confirmed; other patterns untested; [trial](schedule.md#bounded-morning-block-writes-and-restoration-17-december-2026). |
| `2002 / 00 00 00` → `7c` | Main-board version, P19; reply bytes 4–6 | Explicit request | — | 03.01.02 matches IHM; remaining bytes and HMI version unqualified; [identity](identity.md#firmware-identification). |
| `2002 / 04 00`…`04 09` → `7c` | Stored error history, P30; 11-byte replies | Explicit requests | — | Three raw identifiers correlated with IHM codes 046/053/334; date partly decoded, extra record not shown on IHM; [history](error/README.md#error-history-p30). |
| `2004` | Error/status indication, reference definition | RX `77` → `fe` | — | Repeated local multi-identifier announcements observed; active/no-fault semantics and labels unknown; [observations](error/README.md#repeated-local-2004-announcements-2122-december-2026). |

## Operating-hour counters

These owner-accepted interpretations use paired `7c/2000` reads and unsigned LE
words assembled as `low + 65536 * high`, in hours. They are exposed by Developer;
the [measurement record](measurements.md#operating-hour-interpretation) retains
the evidence and limits on source assignment, rollover and reset behavior.

| IDs (low/high) | Interpretation | Write |
|---|---|:---:|
| `44d8/45d8` | Heat pump operating hours | — |
| `56d8/57d8` | Powered-on hours | — |

## Readable candidates with unresolved meanings

These entries establish returned values or matching broadcasts, **not validated
physical semantics**. None has a qualified gateway write.

| IDs | Observation / candidate interpretation | Read | Write | Evidence |
|---|---|---|:---:|---|
| `63a0` | Temperature; one local dome match; app-temperature identification is external Nuos evidence | `7c/2000` | ? | [Snapshots](measurements.md#installer-parameters-and-temperature-candidates) |
| `60a0`, `61a0`, `68a0`, `6ba0`, `6d13`, `6f9e`, `709e`, `70a0`–`73a0` | Returned words; temperature scale/physical meanings are candidates. `68a0` is not a direct P29 match | `7c/2000` | ? | [Snapshots](measurements.md#additional-temperature-candidates-idle-snapshot), [P29 comparison](measurements.md#owner-ihmha-comparisons-17-december-2026) |
| `49ac`, `4aac`, `42ae`, `49ae`, `62a0`, `d140` | Returned words/byte; initial P32 candidates rejected, flag/counter meanings unresolved | `7c/2000` | ? | [Snapshots](measurements.md#installer-parameters-and-temperature-candidates), [IHM changes](measurements.md#p32-owner-ihm-change-17-december-2026) |
| `40af`–`44af` | Returned uint16 values; cycle/duration interpretations unqualified | `7c/2000` | ? | [AF family](measurements.md#xxaf-family); [ordinary-use comparison](measurements.md#ordinary-use-counter-comparison-2230-december-2026) |
| `46d8/47d8`, `4cd8/4dd8`, `4ed8/4fd8`, `52d8/53d8`, `54d8/55d8` | Returned words; 32-bit pairing, units and counter roles unqualified | `7c/2000` | ? | [D8 family](measurements.md#xxd8-family); [grouped 52d8/53d8 read](measurements.md#bounded-grouped-d8-read-17-december-2026); [ordinary-use comparison](measurements.md#ordinary-use-counter-comparison-2230-december-2026) |
| `0f20` | Composite broadcast contains a zero byte; meaning unresolved | RX `2020`; active reads unqualified | ? | [Local broadcast observation](measurements.md#negative-results-and-deferred-cross-device-leads) |
| `c0a0`, `c1a0`, `c8a0`, `d0a0`, `d5a0`, `d6a0`, `d9a0` | Returned bytes; no shower-count mapping | `7c/2000` | ? | [Hot-water snapshots](hot-water.md#franso-register-inventory) |
| `7d47`, `40a9`, `42a0`–`44a0`, `46a0`–`48a0`, `4ca0`, `50a0`, `6ca0`–`6ea0`, `74a0`–`76a0`, `c7a0`, `c9a0`, `cba0`, `d4a0` | Returned values; physical meanings unresolved | `7c/2000` | ? | [Hot-water snapshots](hot-water.md#franso-register-inventory) |
| `7e2b` | Returned value/limits; no energy meaning established | `fe/2001` | ? | [Energy search](energy.md#native-energy-total-research) |
| `ca2a`, `da46`, `d69a`, `c29a` | Individual values/limits; physical meanings unresolved; `ca2a` broadcast causality unconfirmed | See linked record | ? | [Control leads](controls.md#aquanext-semantics-and-original-contract) |
| `d746`, `15f3`, `d3f2`, `db46` | Matching value/limits broadcasts; causality and meanings unconfirmed | `fe/2001` candidates only | ? | [Cross-device follow-up](measurements.md#negative-results-and-deferred-cross-device-leads) |

Unavailable reads and unsuccessful cross-device leads remain in
[measurements](measurements.md#negative-results-and-deferred-cross-device-leads)
and the [D9 energy search](energy.md#native-energy-total-research). A zero
availability mask is not a numeric zero or proof of permanent absence.
P20 HMI version, P29 superheat register and other unmapped installer entries
remain unresolved; P26 minus P25 is a P29 hypothesis, not a discovered register.
