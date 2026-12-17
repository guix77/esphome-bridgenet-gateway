# Aquanext research

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../docs/entities.md).

## Topic status

| Topic | Status / next evidence |
|---|---|
| [Acquisition and publication](acquisition.md) | Implemented; detailed timing and broader-group experiments are deferred. |
| [Controls](controls.md) | Existing adoption evidence; [Silent IHM correlation is observed](controls.md#silent-haihm-correlation-17-december-2026); [Boost sustained ON during heat demand is owner-confirmed](controls.md#sustained-boost-during-heat-demand-17-december-2026). Six-control optimistic presentation accepted by owner. |
| [Clock](clock.md) | Local synchronization and publication observed; untested transitions remain scoped in the evidence. |
| [Holidays](holidays.md) | [Accepted by owner based on IHM programming/stop](holidays.md#owner-acceptance-17-december-2026); task closed. |
| [Energy](energy.md) | Waiting for at least one full day of ordinary data, ideally including an antibacterial cycle. |
| [Experimental measurements](measurements.md) | Instrumentation available; physical meanings, units and correlations remain candidates. |
| [Identification](identity.md) | Main-board diagnostic implemented; no established HMI identification path. |
| [Errors](error/README.md) | [History reception confirmed in HA by the owner](error/README.md#home-assistant-reception-confirmed-17-december-2026); task closed. No concrete active-error read lead. |
| [Weekly schedule](schedule.md) | [IHM/bus correlation](schedule.md#ihm-and-bus-correlation-17-december-2026) covers Sunday/Saturday, all 14 blocks, half-hour ordering and All days restoration; [morning-block writes and restoration](schedule.md#bounded-morning-block-writes-and-restoration-17-december-2026) have Sunday/Saturday IHM confirmation; [passive text readout](../../../docs/entities.md#weekly-schedule) is implemented with automated coverage; no hardware deployment of the new sensor is claimed. |
| [Hot-water availability](hot-water.md) | Exploratory; external API/app/firmware leads archived pending concrete evidence. |

## Qualification summary

Evidence below applies to one Aquanext installation, not every BridgeNet device.
A build/replay or transport ACK/echo alone does not establish hardware adoption.
The table is an index of the observations; dated sections retain their exact
firmware, method, results and limits. Current behavior and entities are described
in [user documentation](../../../docs/entities.md), and open work belongs in [TODO](../../../TODO.md).

| Area | Qualified observations and limits |
|---|---|
| Transport and decoding | Passive reception, synchronous `2000`, deferred `2001`/`200e`, encrypted API/OTA and generic decoding; see [stages 2–4](../../gateway-validation.md#passive-reception-stage-2). Software pad checks are not physical electrical measurements. |
| Acquisition | [Individual reads and one two-register group](acquisition.md#active-acquisition-validation-stage-5), [corrected Standard publication](clock.md#corrected-publication-and-standard-acquisition) and [continuous acquisition lifecycle](acquisition.md#continuous-normal-acquisition). Detailed startup timing, steady cadence and broader groups remain unmeasured; further characterization is deferred. |
| Setpoints and operating modes | [Normal](controls.md#normal-setpoint-write-validation), [reduced](controls.md#reduced-setpoint-write-validation), [schedule mode](controls.md#schedule-mode-write-validation) and [Green/Comfort/Fast](controls.md#heating-mode-write-validation) have bounded write/read-back evidence. |
| Power, Preheat and antibacterial | [Power](controls.md#power-write-validation), [Preheat](controls.md#preheat-write-validation), [antibacterial enablement](controls.md#antibacterial-enablement-write-validation) and [P3 temperature](controls.md#antibacterial-temperature-write-validation) have bounded adoption evidence; installer P3 remains read-only in Standard. |
| Antibacterial interval | [P32 multi-value IHM/bus correlation and owner-confirmed HA display of 30 days](measurements.md#p32-multi-value-qualification-17-december-2026). Read-only diagnostic enabled in Standard and Developer. |
| Silent and tank volume | [Silent generic write/read-back](controls.md#silent-generic-register-trial) and [TANKVOL read](measurements.md#tank-volume-read) are qualified. [Silent IHM correlation](controls.md#silent-haihm-correlation-17-december-2026) is now owner-confirmed; the broad HA diagnostics task was removed by the owner. |
| Boost | [Owner HA/IHM observations](controls.md#boost-write-trial) include transient ON and automatic OFF, including manual activation. Firmware confirmation of ON and sustained activation during heat demand remain unqualified. |
| Clock | [Advanced API and automatic correction](clock.md#api-and-automatic-clock-confirmation-16-december-2026) reached firmware `confirmed`, with matching independent broadcasts and owner IHM verification. This does not qualify every error path or a physical DST transition. |
| Holidays | [IHM activation/stop](holidays.md#holiday-write-validation), [bus/API end-date publication](holidays.md#holiday-end-read-publication-15-december-2026) and [local preparation/programming/stop adoption](holidays.md#local-holiday-preparation-and-explicit-programming-16-december-2026) are observed. Earlier [native confirmation](holidays.md#native-ha-holiday-confirmation-16-december-2026) used another flow; [owner acceptance](holidays.md#owner-acceptance-17-december-2026) closes the task on IHM evidence, without adding a current-window timing trial. |
| Publication and errors | [Read-only native API publication](acquisition.md#read-only-native-api-publication-stage-6) is observed. Aquanext no-fault encoding and applicable error labels remain unresolved; do not provoke faults. |

## Owner IHM inventory

Owner-reported observations on this Aquanext, recorded on 15 December 2026;
no new bus experiment or firmware change accompanies this inventory. Installer
access code: `234`. Heater main-board and HMI software versions are recorded in
P19/P20 below; these are not the gateway version.

“Not recorded” means no value was supplied. Labels, leading zeros and ambiguous
display readings are preserved. The register column distinguishes existing
[supplied-reference](../../../reference/ebusd/config/aquanext.csv) definitions from
candidate matches by label. A reference definition alone does not validate the
numbered IHM entry against bus traffic; P3 has the linked IHM/bus trial.

| Installer entry | Observed value, options or function | Existing register correspondence / evidence |
|---|---|---|
| P1 HC-HP | OFF, HCHP, HP40°C, HP24 | Not mapped |
| P2 ANTBACT | Antibacterial enablement; state not recorded | Reference `0b20`, `anti_legionella`; [write evidence](controls.md#antibacterial-enablement-write-validation) |
| P3 T ANTB | 65 °C; read/write validated | `7d26`; [IHM/bus validation](controls.md#antibacterial-temperature-write-validation) |
| P4 SET MAX | Not recorded | Reference `6b2d`, `installer_p4_set_max` |
| P5 SET MIN | Not recorded | Reference `662d`, `installer_p5_set_min` |
| P6 I-M TMIN | 50 °C | Strong numerical match `738e`; [read evidence](measurements.md#installer-parameters-and-temperature-candidates), differential semantics pending |
| P7 TMAX HP | Not recorded | Reference `692d`, `installer_p7_tmax_hp` |
| P8 TMINAIR | Not recorded | Reference `672d`, `installer_p8_tminair` |
| P9 HYST HP | Not recorded | Reference `6a2d`, `installer_p9_hyst_hp` |
| P10 TANKVOL | 270 L | `4c2d`, [individual read](measurements.md#tank-volume-read) |
| P11 PV MODE | OFF, HP, HE, HP HE | Not mapped |
| P12 PV TSET | 62 °C | Strong numerical match `6e8b`; [read evidence](measurements.md#installer-parameters-and-temperature-candidates), differential semantics pending |
| P13 SG MODE | OFF/ON | Not mapped |
| P14 SYSMODE | STD, OUT, PRHE, SYS | Not mapped |
| P15 BUZZER | ON/OFF | Not mapped |
| P16 SILENT | OFF/ON; currently OFF | Candidate `0b21`; [bus read/write validated](controls.md#silent-generic-register-trial), IHM correlation pending |
| P17 CHARGE | Not recorded | Not mapped |
| P18 FACT RS | Not recorded | Not mapped |
| P19 MB SW | 03.01.02 | Strong match in `2002 / 00 00 00`; [identity response](identity.md#firmware-identification) |
| P20 HMI SW | 04.02.08 | Not mapped |
| P21 T LOW | Not recorded | Candidate `6413`, reference `tank_low_temp` |
| P22 T HIGH | Displayed as P23 on this IHM; value not recorded | Candidate `6313`, reference `tank_high_temp` |
| P23 T DOME | Not recorded | Candidate `6713`, reference `tank_dome_temp` |
| P24 T AIR | Not recorded | Candidate `6513`, reference `outdoor_temp` |
| P25 T EVAP | Not recorded | Reference `6613`, `refrigerant_evaporator_temp`; [later heating correlation](measurements.md#p25p26-owner-ihm-and-ha-correlation-16-december-2026) |
| P26 T SUCT | Not recorded | Reference `6c13`, `refrigerant_suction_temp`; [later heating correlation](measurements.md#p25p26-owner-ihm-and-ha-correlation-16-december-2026) |
| P27 T COND | Not recorded | Candidate `7cfa`, reference `refrigerant_condenser_temp` |
| P28 T DISC | Not recorded | Candidate `7bfa`, reference `refrigerant_hot_gas_temp` |
| P29 T SH | 5 °C | [Later comparisons](measurements.md#owner-ihmha-comparisons-17-december-2026) rule out direct `68a0` mapping; P26 − P25 remains a hypothesis |
| P30 ERRORS | History below | [History response correlations](error/README.md#error-history-p30) through `2002 / 04 xx`; distinct from passive `2004` Error code |
| P31 WI-FI SET | OFF/ON | Not mapped |
| P32 F ANTB | 30 DAYS | [Multi-value qualification](measurements.md#p32-multi-value-qualification-17-december-2026): `712b`, minutes through 20 days and code 28860 for 30 days |
| P33 POWER | ON/OFF | Reference `0220`, `power`; [write evidence](controls.md#power-write-validation) |
| P34 HP TYPE | MASt (probable display reading) | Not mapped |

The P22/P23 numbering discrepancy is unresolved; the transcription does not
renumber subsequent entries or establish which sensor each IHM item reads.
No register is inferred from a similar numerical value or an option name alone.

### P30 error history

| History entry | Displayed code | Displayed date |
|---|---|---|
| 9 | `046` | `81226`; probably 8 December 2026 (08/12/2026), unconfirmed interpretation |
| 8 | `053` | No date displayed |
| 1–7 | `334` | No date displayed |

No entry 10 was present on the inspected IHM; `2002 / 04 09` later returned an
extra record without a date, as preserved in the [bus history](error/README.md#error-history-p30).
The later bus date agrees with the proposed 8 December interpretation; time and
missing-date semantics remain unresolved. These are historical IHM codes, not a
current fault report or a proven mapping to the first byte of bus command `2004`. They do not
qualify the inherited Hybrid/Nimbus labels or an Aquanext no-fault indication;
see the [Error code display requirement](../../../docs/entities.md#business-entities-aquanext).

### User menu

- U7 REPORTS → U7.1 TOTAL displayed **4232 kWh**. No other option was observed.
  This is an IHM reading; the later [DA-family candidate](energy.md#native-lifetime-energy-candidates)
  matches numerically, with scale and reset behavior still unqualified. Tested
  candidates and negative results are maintained in
  [native energy research](energy.md#native-energy-total-research).
- U8 SILENT also accesses P16. See [passive SILENT research](controls.md#silent-candidate)
  and the [generic register trial](controls.md#silent-generic-register-trial) for distinct evidence levels.

Exposure decisions are maintained in the [control exposure policy](../../../docs/entities.md#control-exposure-policy).
Experimental write results remain in their existing validation sections.

## Qualification boundaries

Use an ordinary heating cycle for energy/AF/D8 deltas and further
[P29 calculated-superheat correlation](measurements.md#owner-ihmha-comparisons-17-december-2026).
The P25/P26 assignments and P6/P12 values have owner IHM corroboration. The
[P32 IHM trial](measurements.md#p32-owner-ihm-change-17-december-2026) found no direct
match among the initial candidates. [Passive reanalysis](measurements.md#p32-passive-ihm-trial-17-december-2026)
was followed by [multi-value qualification](measurements.md#p32-multi-value-qualification-17-december-2026),
establishing `712b` and its 30-day code on this installation.

The [subsequent schedule trial](schedule.md#ihm-and-bus-correlation-17-december-2026)
correlates two day edits, all 14 blocks and restoration through All days. Other
slot patterns, intermediate-day mapping and `2050` semantics retain the limits
recorded there; no schedule write format or authorization is inferred.
Ordinary Developer histories can qualify the temperature and counter candidates;
there is no need to exhaust the speculative register list.

Implementation priorities belong in [TODO](../../../TODO.md#aquanext).
The [Developer guide](../../../docs/developer.md#profile-free-research-and-periodic-measurements)
describes how future sampled entities reuse the generic reader/cache. These
research criteria do not change any acquisition allowlist, interval or load policy.

## Open questions

- Establish independent semantics for the current-heating-mode subregisters.
- Resolve sentinel/missing-value handling and limits per Aquanext register, including
  the reference's setpoint-bound discrepancy recorded in the hardware experiment.
- Establish Aquanext-specific error applicability and correct holiday/time-zone
  behavior before functional parity claims.
- Keep sensor-position uncertainty for `63a0` and unnamed reference leads open;
  their presence here does not authorize new reads or discovery.

## Additional research observations, 16 December 2026

The owner-supplied snapshot extends the local temperature and counter notes with
schedule captures, history/identity responses and further positive/negative reads.
Canonical raw responses and their interpretations are consolidated in the
[protocol record](energy.md#native-lifetime-energy-candidates), with
[provenance limits](../../sources.md#december-2026-consolidation). No hardware validation
was repeated during this documentation work. Candidate read values do not qualify
standard-profile entities or write support.

The earlier local notes called the `63a0` dome comparison unverified; the snapshot
reports a matching local dome reading at that instant. This strengthens a
single-sample correlation, not physical sensor identification or validation
against an AquaNext cloud account. The existing counter observation agrees with
the snapshot's raw DA words and exact additive identity; its 10 kJ/count scale
remains a hypothesis pending differential calibration.
