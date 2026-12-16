# Aquanext hardware validation

This record consolidates the Aquanext technical validations of 15–16 December
2026. It describes the tested installation only. Earlier wording is retained in Git
as explained in the [research index](README.md). Deployment procedures belong in
[installation](../docs/installation.md), not this record.

## Qualification summary

Evidence below applies to one Aquanext installation, not every BridgeNet device.
A build/replay or transport ACK/echo alone does not establish hardware adoption.
The table is an index of the observations; dated sections retain their exact
firmware, method, results and limits. Current behavior and entities are described
in [user documentation](../docs/entities.md), and open work belongs in [TODO](../TODO.md).

| Area | Qualified observations and limits |
|---|---|
| Transport and decoding | Passive reception, synchronous `2000`, deferred `2001`/`200e`, encrypted API/OTA and generic decoding; see [stages 2–4](#passive-reception-stage-2). Software pad checks are not physical electrical measurements. |
| Acquisition | [Individual reads and one two-register group](#active-acquisition-validation-stage-5), [corrected Standard publication](#corrected-publication-and-standard-acquisition) and [continuous acquisition lifecycle](#continuous-normal-acquisition). Full-profile startup lateness, steady cadence and broader groups remain to qualify. |
| Setpoints and operating modes | [Normal](#normal-setpoint-write-validation), [reduced](#reduced-setpoint-write-validation), [schedule mode](#schedule-mode-write-validation) and [Green/Comfort/Fast](#heating-mode-write-validation) have bounded write/read-back evidence. |
| Power, Preheat and antibacterial | [Power](#power-write-validation), [Preheat](#preheat-write-validation), [antibacterial enablement](#antibacterial-enablement-write-validation) and [P3 temperature](#antibacterial-temperature-write-validation) have bounded adoption evidence; installer P3 remains read-only in Standard. |
| Silent and tank volume | [Silent generic write/read-back](#silent-generic-register-trial) and [TANKVOL read](#tank-volume-read) are qualified. Silent IHM correlation and HA installer-diagnostic checks remain pending. |
| Boost | [Owner HA/IHM observations](#boost-write-trial) include transient ON and automatic OFF, including manual activation. Firmware confirmation of ON and sustained activation during heat demand remain unqualified. |
| Clock | [Advanced API and automatic correction](#api-and-automatic-clock-confirmation-16-december-2026) reached firmware `confirmed`, with matching independent broadcasts and owner IHM verification. This does not qualify every error path or a physical DST transition. |
| Holidays | [IHM activation/stop](#holiday-write-validation), [bus/API end-date publication](#holiday-end-read-publication-15-december-2026) and [local preparation/programming/stop adoption](#local-holiday-preparation-and-explicit-programming-16-december-2026) are observed. Earlier [native confirmation](#native-ha-holiday-confirmation-16-december-2026) used another flow; the current 360-second window and optimistic reconciliation still need hardware qualification. |
| Publication and errors | [Read-only native API publication](#read-only-native-api-publication-stage-6) is observed. Aquanext no-fault encoding and applicable error labels remain unresolved; do not provoke faults. |

## Tested unit and off-bus installation

- Chaffoteaux Aquanext Split Inverter 270 L with an ebusd Adapter v5 C6 Stick:
  ESP32-C6FH4 revision 0.2, integrated 4 MiB flash.
- Initial USB flash used native macOS esptool 5.7.0 while eBUS was disconnected.
  Secure Boot/Flash Encryption were disabled; no eFuse was changed. The original
  full-flash backup remained SHA-valid and untouched.
- Factory image: 925,936 bytes, SHA-256
  `5c906702c5f3ab8fb6073bdff96accaa20bb29a242283a73a32fac1e6fd0b470`.
  Write verification passed. ROM remained in download mode after USB resets;
  disconnect/reconnect without holding the button allowed application boot.
- Encrypted API and Docker LAN access to API/OTA were verified off bus. Initial
  diagnostics were passive/not busy/not wedged, with no transactions or frames.
  One isolated RX byte was not treated as a telegram. Initial free heap was about
  297 kB, minimum 289,104 bytes, largest block 278,528; this was not a load test.
- Subsequent encrypted OTA worked and retained identity/keys. Historical hostname
  changes are not protocol evidence; current naming is in configuration docs.
  A 25-character base name with MAC suffix was rejected by ESPHome; its limit
  explains the shorter current default. No OTA password or new secret was added.

Stage 1's offline preparation established reproducible configuration/build,
policy tests and replay tools, but made no physical compatibility claim. Earlier
build sizes and routine test totals are historical Git data, not current limits.

## Owner IHM inventory

Owner-reported observations on this Aquanext, recorded on 15 December 2026;
no new bus experiment or firmware change accompanies this inventory. Installer
access code: `234`. Heater main-board and HMI software versions are recorded in
P19/P20 below; these are not the gateway version.

“Not recorded” means no value was supplied. Labels, leading zeros and ambiguous
display readings are preserved. The register column distinguishes existing
[supplied-reference](../reference/ebusd/config/aquanext.csv) definitions from
candidate matches by label. A reference definition alone does not validate the
numbered IHM entry against bus traffic; P3 has the linked IHM/bus trial.

| Installer entry | Observed value, options or function | Existing register correspondence / evidence |
|---|---|---|
| P1 HC-HP | OFF, HCHP, HP40°C, HP24 | Not mapped |
| P2 ANTBACT | Antibacterial enablement; state not recorded | Reference `0b20`, `anti_legionella`; [write evidence](#antibacterial-enablement-write-validation) |
| P3 T ANTB | 65 °C; read/write validated | `7d26`; [IHM/bus validation](#antibacterial-temperature-write-validation) |
| P4 SET MAX | Not recorded | Reference `6b2d`, `installer_p4_set_max` |
| P5 SET MIN | Not recorded | Reference `662d`, `installer_p5_set_min` |
| P6 I-M TMIN | 50 °C | Strong numerical match `738e`; [read evidence](protocol.md#installer-parameters-and-temperature-candidates), differential semantics pending |
| P7 TMAX HP | Not recorded | Reference `692d`, `installer_p7_tmax_hp` |
| P8 TMINAIR | Not recorded | Reference `672d`, `installer_p8_tminair` |
| P9 HYST HP | Not recorded | Reference `6a2d`, `installer_p9_hyst_hp` |
| P10 TANKVOL | 270 L | `4c2d`, [individual read](#tank-volume-read) |
| P11 PV MODE | OFF, HP, HE, HP HE | Not mapped |
| P12 PV TSET | 62 °C | Strong numerical match `6e8b`; [read evidence](protocol.md#installer-parameters-and-temperature-candidates), differential semantics pending |
| P13 SG MODE | OFF/ON | Not mapped |
| P14 SYSMODE | STD, OUT, PRHE, SYS | Not mapped |
| P15 BUZZER | ON/OFF | Not mapped |
| P16 SILENT | OFF/ON; currently OFF | Candidate `0b21`; [bus read/write validated](#silent-generic-register-trial), IHM correlation pending |
| P17 CHARGE | Not recorded | Not mapped |
| P18 FACT RS | Not recorded | Not mapped |
| P19 MB SW | 03.01.02 | Strong match in `2002 / 00 00 00`; [identity response](protocol.md#firmware-identification) |
| P20 HMI SW | 04.02.08 | Not mapped |
| P21 T LOW | Not recorded | Candidate `6413`, reference `tank_low_temp` |
| P22 T HIGH | Displayed as P23 on this IHM; value not recorded | Candidate `6313`, reference `tank_high_temp` |
| P23 T DOME | Not recorded | Candidate `6713`, reference `tank_dome_temp` |
| P24 T AIR | Not recorded | Candidate `6513`, reference `outdoor_temp` |
| P25 T EVAP | Not recorded | Reference `6613`, `refrigerant_evaporator_temp`; [later heating correlation](#p25p26-owner-ihm-and-ha-correlation-16-december-2026) |
| P26 T SUCT | Not recorded | Reference `6c13`, `refrigerant_suction_temp`; [later heating correlation](#p25p26-owner-ihm-and-ha-correlation-16-december-2026) |
| P27 T COND | Not recorded | Candidate `7cfa`, reference `refrigerant_condenser_temp` |
| P28 T DISC | Not recorded | Candidate `7bfa`, reference `refrigerant_hot_gas_temp` |
| P29 T SH | 5 °C | Later `68a0` candidate is a separate 3.4 °C observation; [semantics pending](protocol.md#installer-parameters-and-temperature-candidates) |
| P30 ERRORS | History below | [History response correlations](protocol.md#error-history-p30) through `2002 / 04 xx`; distinct from passive `2004` Error code |
| P31 WI-FI SET | OFF/ON | Not mapped |
| P32 F ANTB | 30 DAYS | Four [register candidates](protocol.md#installer-parameters-and-temperature-candidates), individual roles/units pending |
| P33 POWER | ON/OFF | Reference `0220`, `power`; [write evidence](#power-write-validation) |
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
extra record without a date, as preserved in the [bus history](protocol.md#error-history-p30).
The later bus date agrees with the proposed 8 December interpretation; time and
missing-date semantics remain unresolved. These are historical IHM codes, not a
current fault report or a proven mapping to the first byte of bus command `2004`. They do not
qualify the inherited Hybrid/Nimbus labels or an Aquanext no-fault indication;
see the [Error code display requirement](../docs/entities.md#business-entities-aquanext).

### User menu

- U7 REPORTS → U7.1 TOTAL displayed **4232 kWh**. No other option was observed.
  This is an IHM reading; the later [DA-family candidate](protocol.md#native-lifetime-energy-candidates)
  matches numerically, with scale and reset behavior still unqualified. Tested
  candidates and negative results are maintained in
  [native energy research](protocol.md#native-energy-total-research).
- U8 SILENT also accesses P16. See [passive SILENT research](protocol.md#silent-candidate)
  and the [generic register trial](#silent-generic-register-trial) for distinct evidence levels.

Exposure decisions are maintained in the [control exposure policy](../docs/entities.md#control-exposure-policy).
Experimental write results remain in their existing validation sections.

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
[parameter snapshots](protocol.md#installer-parameters-and-temperature-candidates)
remain distinct evidence.

## Passive electrical/software checks (stage 2)

Before bus reconnection, the UART driver reported 2400 baud, 8 bits (enum 3), no
parity (0), one stop bit (1), with inverted TX/RX and the official RX14/TX15 mapping.
Five software samples of GPIO15 read low, as expected for this interface's UART
idle configuration. Only pad input observation was enabled; UART output routing
was unchanged. No analog voltage, startup transient or isolated eBUS-side waveform
was measured. The official pin table is not a full electrical schematic.

The off-bus capture had no TX event, transaction, response, CRC or overflow event.
No concrete incompatibility was found that required a transport modification.
The user then reconnected eBUS for a short passive check.

## Passive reception (stage 2)

Private source: captures/raw/stage2-connected-01.jsonl, 45 seconds; hash in the
[capture provenance table](captures/README.md). The disconnected source is
captures/raw/stage2-disconnected.jsonl. Detailed analysis stays privately in
`.esphome/stage2-analysis.json`.

- 1,599 UART bytes in 54 RX blocks, no TX block; 11 hub frames, all replayed
  CRC-valid with identical addresses, command and data. Two `a9 01` escapes
  correctly became logical `aa`. No unfinished tail.
- 69 firmware events, consecutive sequences 334–402, one boot, no gap. Collector
  close was the only disconnect. Four stats snapshots stayed passive, not busy
  or wedged; transaction/failure/arbitration/CRC/overflow counts were zero.
- Free heap was 295,988 bytes throughout; minimum 285,988, largest block 278,528.
- Window counters showed RX +1,078 and frames +7 while in-window UART blocks
  totalled 1,074 bytes. Non-atomic block/counter boundaries explain why a four-byte
  window difference cannot establish physical loss or completeness.
- All messages were `77` → `fe`, `2010`: nine legacy `d69a` composite matches
  (initial CSV SIN field 1, BCD mode 0/off) and two `da46` observations. Unused
  bytes remained raw. Stage 4 later decomposed the composite structurally;
  see [protocol research](protocol.md#aquanext-semantics-and-original-contract).

No unicast reply, temperature, setpoint, clock or holiday coverage was established
by this window. No crash, visible heap drift or instrumented loss was found;
no endurance or silent-physical-loss claim follows.

## Authorized active reads (stage 3)

Private sources: captures/raw/stage3-baseline-01.jsonl and
captures/raw/stage3-active-01.jsonl; analysis in `.esphome/stage3-analysis.json`.
The baseline lasted 20 seconds, observed source `77` to `fe` and no source `31`,
with zero TX/CRC/arbitration/overflow counters. This did not prove that no silent
peer could use `31`; the observed-address conflict veto remained enabled.

During this experiment only, temporary OTA enablement allowed a 40-second session.
Encrypted API verified identity, followed by six seconds of observation before
arming. One request at a time, at least five seconds between starts:

| Request | Observation and reference interpretation |
|---|---|
| `2000` → `7c`, ID `6313`, request ID 3001 | Synchronous reply begins `01`; signed LE value /10 = 20.2 °C, the reference's upper tank temperature. Master/reply CRC and target/initiator ACKs valid. Admission to result: 68 ms. |
| `2001` → `fe`, ID `6126`, request ID 3002 | Broadcast sent, then `200e` from `77` to `fe`: 55.0 °C, limits 40.0–70.0 °C, signed LE /10. One matching candidate. |

The deferred frame was decoded 63 ms after `broadcast_sent`, or 58 ms after the
final TX SYN by software timing. Starts were 6,294 ms apart. No competing
`2001/6126` request was observed and only one answer matched, a strong experimental
association without inventing a broadcast transaction ID.

No independent temperature measurement or sensor-position/calibration check was
performed. The received maximum 70 °C is an observation, not a universal bound;
the original HA normal setpoint allows 75 °C. The reference was not altered.

Both transactions succeeded: zero failures, arbitration losses or CRC errors.
There was one source-`31` TX start per request, no observed retry; upstream echo
and handshake handling remained unchanged, with final SYN captured. Configured
arbitration delay was 200 microseconds, not an electrical timing measurement.
No collision was deliberately induced.

Eleven valid RX telegrams were replayed: two own transactions and nine foreign
frames. The nine passive callbacks exactly matched the foreign replay frames;
the own unicast reply matched its active result. Six foreign frames occurred
during the session and two after close, with one earlier foreign frame in the
full capture. A passive-response count of zero does not contradict the active
reply delivered through its own callback.

The capture had 99 consecutive events (sequences 15–113), seven experiment actions,
no overflow, sequence gap or reset. Free heap stabilized at 295,804 bytes, minimum
285,812 and largest block 270,336. This short result establishes no long-term bound.
Session close left passive/not busy/not wedged state. The read lock was restored
and redeployed through encrypted OTA; a session-open request was then rejected,
with no transaction or TX during closure verification. No other register was read.

## Decoder validation (stage 4)

Cross-source offline replay evidence is owned by
[protocol research](protocol.md#cross-source-decoder-replay). No new active read
was performed for stage 4. Encrypted OTA deployed the decoder with the read lock
unchanged; encrypted API confirmed the existing name and MAC identity afterward.
Version remained 0.1.0; the upstream transport was unchanged.

Private source: captures/raw/stage4-passive-01.jsonl, 45 seconds; analyses in
`.esphome/stage4-live-analysis.json` and `.esphome/stage4-final-validation.json`.

- 74 consecutive firmware events, one boot, no TX event or sequence gap.
- Thirteen frame callbacks; all embedded structural results matched Python,
  including explicit unsupported-command handling.
- Twelve complete raw telegrams were CRC-valid: eleven `2010` and one unsolicited
  `203b`. These exactly matched the first twelve callbacks. `203b` was observed
  only, never sent.
- The final callback immediately preceded collector close, before the final UART
  chunk was exported: only eight of fourteen required wire bytes were available.
  It is a boundary fragment, not a thirteenth complete raw replay match. Its
  callback result matches Python, but full raw equivalence cannot be claimed.
- Replay was corrected to expose pending bytes as fragments at disconnect/gap/
  connection boundary/reboot instead of silently clearing them. The minimal
  [boundary excerpt](captures/README.md) preserves the truncation.
- Five snapshots stayed passive, not busy or wedged. Successes, failures,
  arbitration losses, CRC errors and dropped events were zero.
- Free heap: 294,508 then 294,500 bytes; minimum 286,532; largest block 270,336
  throughout. Maximum captured JSON record: 351 bytes. No reset or drift beyond
  the initial eight-byte change was observed in this short window.

Fresh passive validation covers observed `2010` structures. Other supported
layouts use historical Aquanext/Nimbus replay and synthetic tests as documented
in protocol research. This is not a universal device, electrical timing,
lossless-capture or endurance claim. No HA entity migration, write or new register
search was performed.

## Passive cache validation (stage 5)

A 23-second off-session capture on the same unit checked the new cache through
the encrypted API, with reads/writes disabled and no configured polls. Identity
was checked before requesting only cache/statistics snapshots. Private source:
`captures/raw/stage5-passive-01.jsonl`, SHA-256
`961990fc157ec9af8e4cd0db3920eca06ee9214e190c15af9baedbfeec118084`.
The tested OTA image SHA-256 was
`e888483af9abeb29b746a6bd6b7bb1769cab9583dc644f526c81be9ff407fd0f`;
this validates the passive cache path, not later active scheduling refinements.

Six complete `2010` telegrams replayed successfully; fresh cache entries for
`d69a`, `c29a` and `6147` matched their received bytes. There were 42 consecutive
firmware events, one boot, no gap, no TX and no reported queue/CRC/arbitration
error. Snapshots stayed passive, not busy or wedged. Free heap snapshots were
288,952 / 288,944 / 287,344 bytes, minimum 279,956; largest block 270,336 throughout.
These few samples are not a memory-stability assessment.

No active cadence, grouped-read compatibility or write acceptance was tested.
At this read-only checkpoint, all real write families, especially clock/holiday
encoding and confirmation, remained hardware-unverified and require explicit authorization before transmission.
Existing protocol excerpts already represent these broadcast structures; no
additional duplicate capture is published.

The final scheduling revision was also deployed with the same default locks and
an empty poll list. Encrypted API identity and passive/not-busy/not-wedged
statistics were checked after reboot; no active session was opened. The earlier
capture above remains evidence for the passive cache path only.

## Active acquisition validation (stage 5)

The owner authorized reads of known registers only. Two bounded sessions tested
the standard YAML acquisition profile and a separate two-register grouping profile.
No register write or write session was requested. Source captures remain private
and retain all UART blocks, frames, events and timestamps at exported resolution:

| Capture | SHA-256 |
|---|---|
| `captures/raw/stage5-standard-01.jsonl` | `8afaf1071f0bd3a845932a6d98a347e3fa5dad4b79c073b6ba2009ef31bca570` |
| `captures/raw/stage5-group-01.jsonl` | `2efc7015aa0d837dc5a74dd6ef742fcd66fd8291fafca6aaac045ca525dc74c0` |

The standard observation lasted about 150 seconds after arming (180-second
permission budget); the grouping observation about 78 seconds (110-second budget).
Both sessions drained pending transport before explicit close. Final OTA restored
the standard YAML profile with reads/writes locked and grouping disabled. Encrypted
API identity, passive statistics and rejection of an arm request were verified.

### Standard profile and coexistence

All 22 known readable IDs were acquired: 16 synchronous and six deferred-register
families. The capture replay has 75 complete valid telegrams, including 19 own
`2000` and six own `2001` transactions. All 25 transactions succeeded. Two explicit
requests (701/702) shared one physical read; request 703 returned `cached` without
sending. There were 902 consecutive firmware events, one boot and no export gap,
CRC error, transaction failure, arbitration loss or reported queue overflow.
Synchronous admission/result software delays ranged from 91 to 125 ms.
Minimum spacing between application starts was 5,000 ms; it was not reduced.

Temperature repeats were observed, but the full cold-start backlog delays the
nominal 60-second target: two refrigerant registers repeated after 75,156 ms and
`6313` after 130,465 ms following an explicit initial read. The configured queue
deadline is now 180 seconds so this initial work is not discarded at the former
30-second application deadline. This is not a claim that every temperature arrives
within 60 seconds during startup. Steady-state cadence remains to be characterized.
Five-minute user and hourly installer intervals were configured, not observed
through a complete cycle; installer startup reads were observed.

Snapshot ages of 1 ms versus 60 seconds produced stale/fresh distinctions while
retaining last values. Broadcast heating-state/target data updated passively and
were never polled. Valid deferred broadcasts refreshed the common cache. The
capture did not establish an unsolicited broadcast period sufficient to suppress
all user-parameter polling; do not claim that frequency qualification is complete.
No Home Assistant publication or research downsampling was introduced.

One final raw fragment corresponds to a callback at the capture boundary: 51
foreign callbacks versus 50 complete foreign replay telegrams. No sequence loss
was reported, but complete raw equivalence is not claimed for that final fragment.

### Grouped `2000` and arbitration

A request containing `6413` and `6313` returned a full mask and two valid values.
The selected wire evidence is in [capture provenance](captures/README.md#stage-5-grouped-read-comparison).
Both grouped values were 28.6 °C by the reference scaling. Subsequent individual
reads gave `6313` = 28.6 °C, `6413` = 28.8 °C and later `6313` = 28.7 °C. These
non-simultaneous samples support coherent decoding, not strict temporal equality,
sensor independence or physical calibration. The near-identical temperature
research remains deferred until parity.

The group capture contains 29 valid telegrams (four own `2000` transactions) and
one two-byte noise item. All four transactions succeeded; there was one reported
arbitration loss, zero CRC errors, zero final failures and no export gap or drop.
There were 281 firmware events and one boot. Synchronous delays ranged from
67 to 5,105 ms; the longer delay includes the arbitration/retry path. No collision
was deliberately provoked. The transport remained unchanged. This validates the
two-ID pair only, not eight-ID batches, mixed profile groups or partial masks.

## Normal setpoint write validation

The owner explicitly authorized exactly three writes of normal setpoint `6126`:
unchanged, minus 1 °C, restoration, with no value above the initial setpoint.
The heater was reported to be heating. Temporary read/write enablement used an
empty poll list and five-second minimum spacing; no other write family was used.

| Step | Requested | Subsequent independent read-back |
|---|---|---|
| Initial read | No write | 55.0 °C |
| Unchanged value | 55.0 °C | 55.0 °C |
| Decrease | 54.0 °C | 54.0 °C |
| Restore | 55.0 °C | 55.0 °C |

All setting operations reached firmware `confirmed`, followed by explicit reads.
Final restoration was confirmed at firmware ms 81,862; independent request 903
completed at ms 102,025 and still reported 55.0 °C. Device-reported limits were
40–70 °C throughout. Raw CRC-valid replay verifies exactly three own `200e`
setting telegrams, all `6126`, with integer tenths 550 / 540 / 550. No requested
or transmitted setpoint exceeded the initial value. This validates reported
setpoint adoption, not independent water temperature or electrical heater activity.

Full-resolution source: `captures/raw/stage5-normal-write-01.jsonl`, SHA-256
`57bd6dd92b3acb841cedf96d46a2d146513b343b63f00b706707a86898dbf02c`.
The capture contains 483 firmware events; wire framing statuses: 56 ok, 1 noise.
Minimal wire provenance is in [captures](captures/README.md#normal-setpoint-writes).
Read/write sessions were closed before restoring the standard locked firmware.
No other write family has been validated by this experiment.

Transport diagnostics for the normal-setpoint experiment: ten successful own
transactions (seven reads, three writes), zero final failures, zero CRC errors,
zero export gaps or reported drops, and one arbitration loss recovered by the
upstream transport. One short wire noise item is retained. The final locked OTA
completed only after the restoration confirmation and independent read-back.

## Reduced setpoint write validation

The owner explicitly confirmed that reduced setpoint `6226` was not driving the
current heating cycle and authorized unchanged/minus-1-degree/restoration writes.
This prerequisite is owner confirmation, not an independently instrumented
operating-mode determination. No other write family was authorized or exercised.

The initial read was 45.0 °C. Writes of 45.0, 44.0 and 45.0 °C each reached
`confirmed` and were followed by independent read-backs of those same values.
Raw CRC-valid replay verifies exactly three `2020/6226` writes, no increase above
the initial value, and no other own write command. Sessions were closed only after
restoration confirmation and read 903 succeeded. The standard locked firmware
was restored afterward. Version remains 0.1.0; the transport is unchanged.

Private full-resolution source: `captures/raw/stage5-reduced-write-01.jsonl`,
SHA-256
`0b861deb3ba8fc1f91e59cc024d0e309d1f12aaf39b079c68873e12c655511ef`.
Transport counters: {'ok': 10, 'failed': 0, 'crc_errors': 0, 'bus_lost': 2, 'dropped': 0}; export gaps: 0.
Minimal original bytes are in [capture provenance](captures/README.md#reduced-setpoint-writes).

No passive `2070` clock telegram was observed in this capture. The reference's
clock entry is a broadcast definition (`b`), not an active read request. The host
`clock-read` command decodes VTM + HDA from received `2070` frames without sending
anything, preserves extra bytes and flags invalid calendar data. No clock write
was performed; the owner deferred that trial until after 11:00 local time while
the programmed heating window is active.

## Schedule mode write validation

The owner authorized exactly two writes of `c028`, from Schedule (`1`) to Always
on (`2`) and back to Schedule, during the reported programmed heating window.
Current heating mode was reported as Off beforehand; this alone does not establish
completion of an antibacterial cycle or absence of subsequent hot-water demand.
No power-off operation was needed or sent. The temporary firmware had an empty
poll list to isolate the setting and its verification reads, with unchanged
five-second transaction spacing and transport. Read/write sessions were bounded
to 240/210 seconds; no other write family was exercised.

| Step | Requested | Fresh independent read-back |
|---|---|---|
| Initial read | No write | Schedule (`1`) |
| Select Always on | `2` | `2` |
| Restore Schedule | `1` | `1` |

Both writes reached firmware `confirmed`, followed by explicit independent reads.
Reported limits were `1`–`2` throughout. The original mode was independently
verified before closing both sessions. Raw CRC-valid replay contains exactly two
own `2020/c028` writes with values `2`, `1`, plus five `2001/c028` reads. All seven
transactions succeeded, with zero final failures, CRC errors, arbitration losses,
drops or export gaps. The capture has 408 records and 50 complete CRC-valid
telegrams. No other own command was observed.

This validates device-reported schedule-mode adoption and restoration. Both modes
permit heating inside the reported programmed window; this trial does not qualify
out-of-window behavior or prove a thermal effect from the mode change. No time-slot
data, setpoint, antibacterial enablement, clock or power setting was written.
Version remains 0.1.0 and the upstream transport is unchanged.

Private source: `captures/raw/stage5-schedule-write-01.jsonl`, SHA-256
`ec3b6809a87f56581f4722db4172d72f1ffd4182db2279d4ea4ad9e40373b2a5`.
See [minimal wire provenance](captures/README.md#schedule-mode-writes).

After the restoration read-back and explicit session closure, encrypted OTA
restored the standard firmware with both reads and writes locked. The original
poll profile and its frequencies were restored unchanged. A minimal post-OTA API
check verified the expected device, passive/idle transport and zero active
transactions on the new boot. No further acquisition session was opened.

## Heating mode write validation

All three `de89` values — Green (`0`), Comfort (`1`) and Fast (`2`) — are
validated by firmware-confirmed writes, independent read-back and owner
confirmation on the heater IHM. The trials followed Green → Comfort → Green
and Green → Fast → Green; Green was restored.

## Preheat write validation

Preheat `0c88` was initially OFF (`0`) by read-back and owner IHM confirmation.
Exactly two writes tested ON (`1`) then OFF (`0`); both reached firmware `confirmed`
through read-back, and the owner confirmed both states on the IHM. The initial OFF
state was restored, the write window closed and continuous acquisition remained active.

## Tank volume read

On 15 December 2026, an owner-authorized individual `7c/2000` request for `4c2d`
returned `01 0e 01`: availability mask `01`, followed by little-endian `0x010e`
= 270 litres, matching P10 TANKVOL on the IHM. This establishes the read mapping;
no write was attempted. The native entity is an installer diagnostic, disabled
by default. This records the completed read, without repeating the experiment.

## SILENT generic register trial

On 15 December 2026, the owner authorized candidate `0b21` OFF → ON → OFF via
the generic API, deferring IHM validation. The target was `7c`; each read was a
new `2000` transaction with payload `0b 21`, without cache reuse.

| Step | `2020` write payload | Independent `2000` response |
|---|---|---|
| Initial state | No write | `01 00` |
| Request ON | `0b 21 01` | `01 01` |
| Restore OFF | `0b 21 00` | `01 00` |

In each read, `01` is the available-register mask and the following byte is the
value. Exactly two writes and three reads completed successfully; each used a
distinct request ID. Raw API status `completed` establishes transport completion;
the separate reads establish register adoption of `1` and restoration to `0`.
The initial `0` agrees with the previously reported IHM OFF state, but no IHM
change or acoustic effect was checked in this trial. The SILENT function mapping
and final HA switch remain pending IHM correlation. No typed profile support was
added, and no compilation, OTA or replay was performed.

Read/write sessions were bounded to 240/180 seconds and closed afterward, with
normal acquisition restored. Final diagnostics reported no failed transactions,
CRC errors or export drops. Private sources are
`captures/raw/silent-0b21-cycle-20261215-01-{initial,on,on-read,off,off-read}.jsonl`.

## Boost write trial

Boost `1a21` was initially OFF (`0`) by read-back and owner IHM confirmation.
Exactly two writes requested ON (`1`) then OFF (`0`). The ON write was sent but
ended `unconfirmed`; the owner observed ON followed by OFF on the IHM before the
second write. The OFF write reached firmware `confirmed`, and the owner confirmed
final OFF on the IHM. The write window was closed and continuous acquisition
remained active.

The owner subsequently reported that manual activation from the heater IHM also
returns automatically to OFF after a few seconds, with a dome temperature of
58.8 °C and a 55 °C setpoint. This is owner-reported IHM evidence, without a new
bus capture or gateway write. It corroborates the transient activation seen after
the gateway command; immediate return to OFF is therefore not specific to that
command. The temperature being above the setpoint is a possible explanation,
not a demonstrated cutoff rule. Activation is validated at the IHM observation
level under these conditions; sustained ON during heat demand and firmware
read-back confirmation of ON remain unqualified.

The owner also confirmed Boost ON/OFF operation in Home Assistant. This is
owner-reported HA validation of the native control, in addition to the IHM
observations above; no new Boost write was made during the clock-confirmation
trial. It does not establish firmware read-back confirmation of ON or sustained
activation during heat demand.

## Power write validation

Power `0220` was initially read as ON (`1`). Exactly two writes tested OFF (`0`)
then ON (`1`); both reached firmware `confirmed` through read-back, restoring the
initial state. The owner also confirmed OFF followed by ON on the heater IHM.
The write window was closed and continuous acquisition remained
active, with no final failure or CRC error. One arbitration loss was recovered.

## Antibacterial enablement write validation

Antibacterial enablement `0b20` was initially ON (`1`) by read-back and owner IHM
confirmation. Exactly two writes tested OFF (`0`) then ON (`1`); both reached
firmware `confirmed` through read-back, and the owner confirmed both states on the
IHM. The initial ON state was restored, the write window closed and continuous
acquisition remained active.

## Antibacterial temperature write validation

Antibacterial temperature `7d26` is validated in read/write operation: the initial
read reported 65 °C with limits of 60–70 °C; writes to 64 °C and restoration to
65 °C reached firmware `confirmed` through read-back. The final setting is 65 °C.
A follow-up trial on 15 December 2026 identified the setting as installer-menu
P3 — T ANTB. A fresh read again reported 65 °C (limits 60–70 °C); one gateway
write to 64 °C reached firmware `confirmed`, and the owner verified 64 °C on the
IHM. The owner then manually restored 65 °C on the IHM; a fresh authorized read
confirmed 65 °C. No gateway restoration write was sent. Both sessions were closed
and normal acquisition resumed. The final setting is 65 °C.

## Holiday write validation

Holidays `2071` were initially inactive by the gateway entity and owner IHM
confirmation. Exactly two commands were sent: activation until 2026-12-16 11:00
in device-local time (`03 00 0b 10 0c 1a 00`), then Stop Holidays
(`00 ff ff ff ff ff ff`). The owner confirmed ON after activation and OFF after
Stop Holidays, restoring the initial state. The return date was not consultable
on the IHM after setting, so its adoption was not independently verified.
Both operations ended firmware `unconfirmed`, as automatic confirmation is not
implemented. The write window was closed and continuous acquisition remained active.

### Holiday end read publication (15 December 2026)

With the standard profile running, an authorized typed `2071` write requested
18 December 2026 at 14:37 device-local time, flag `0`. The Aquanext subsequently
broadcast `03 25 0e 12 0c 1a 00` from `77` to `fe` (CRC-valid). The native API
published `2026-12-18T13:37:00Z`, Holidays active true; the owner confirmed
18 December at 14:37 and active holidays in HA. The earlier IHM activation
validation above was reused, not repeated. The write ended `unconfirmed`;
this independent observation does not add firmware automatic confirmation.

One typed stop was then sent. Publication initially retained the prior date;
a later Aquanext `2071` broadcast contained `00 00 00 00 00 00 00`,
without establishing exclusive causality for the stop command.
The owner next selected three holiday days on the IHM, which displayed no return
hour. Its CRC-valid `77` → `fe` broadcast was `03 3b 17 11 0c 1a 00`:
17 December 2026 at 23:59 device-local time. The native API reported
`2026-12-17T22:59:00Z` and Holidays active true; the owner confirmed
17 December at 23:59 and active holidays in HA. This records the observed
result of the IHM selection, not an assumed three-times-24-hour duration.
A final typed stop was sent once; the heater subsequently broadcast
`00 ff ff ff ff ff ff`. The native API then reported Holidays active false and
Holiday end missing (`missing_state=true`), restoring inactive holidays.
All three typed commands ended `unconfirmed`; none was resent. The bounded
read/write sessions were closed and normal acquisition restored after each
command. No acquisition interval, allowlist or transport setting changed.
Minimal frame events and private-source hashes are retained in the
[capture provenance](captures/README.md#aquanext-holiday-end-publication).

### Native HA holiday confirmation (16 December 2026)

The owner programmed Holiday end in HA for 29 December 2026 at 00:00
device-local time. The CET's CRC-valid `77` → `fe` broadcast matched the date;
firmware request 1879048193 reached `confirmed` 25.117 seconds after `sent`.
HA published the matching end date and Holidays active ON.

The owner reported selecting the date first, then setting 18:30 separately,
and using Stop holidays. The requested 18:30 was not observed on the bus or in
the published state. Subsequent native requests 1879048194–1879048196 each
reached `sent`, then `unconfirmed` after 30 seconds. Offline decoding of UART TX
and CRC-valid RX echoes identifies all three as `31` → `fe` stop commands with
`00 ff ff ff ff ff ff`; no 18:30 activation was emitted in this initial window.
No subsequent CET
`2071` broadcast was observed, including at least 42 seconds after the last send.
HA still reported active holidays at the state check after the second stop. The IHM was unavailable for verification, so adoption of the
time edit and stop remains unknown; neither is qualified. The observer sent no
writes, opened no research sessions and changed no firmware or acquisition
settings. Normal acquisition remained enabled with both research sessions closed.

At the owner's request, one subsequent advanced typed write explicitly requested
29 December 2026 at 18:30 device-local time. Request 548652336 reached `sent`,
but no matching CET broadcast was observed. It ended `unconfirmed` when the
bounded write window expired 27.737 seconds after `sent`, before the full
30-second confirmation deadline. HA reported Holidays active OFF and no end
date; adoption of 18:30 is not established. No retry was sent. Final diagnostics
showed normal acquisition enabled and both research sessions closed.

### Post-OTA native HA holiday trial (16 December 2026)

After deploying the 120-second confirmation/coalescing changes, the owner set
29 December in HA, then separately selected 18:30 and 18:35. Only the midnight
request reached the native control handler and was emitted (CRC-valid UART RX
echo); no accepted or rejected time-edit request was logged. It ended
`unconfirmed` at 120.005 seconds. The CET subsequently broadcast the matching
midnight date at 138.440 seconds after `sent`, establishing adoption after the
confirmation deadline; HA also displayed 00:00. The owner's subsequent Stop
holidays command was emitted with the established stop payload and also ended
`unconfirmed` at 120.005 seconds. No CET stop broadcast was observed through at
least 158 seconds after sending; HA still reported active holidays at the final
state check, so stop adoption remains unknown. Normal acquisition continued,
both research sessions stayed closed and no observer parameter writes were sent.
The successive HA time edits and stop confirmation remain unqualified.

### Local holiday preparation and explicit programming (16 December 2026)

After the preparation-only OTA, the owner edited Holiday end to 29 December
2026, then 18:00 and 18:30. Each edit was immediately published locally; no
gateway bus write occurred during preparation. Program holidays emitted exactly
one `31` → `fe` `2071` command with the complete 18:30 date. Its CRC-valid UART
echo matched the request. Firmware returned `unconfirmed` at 120.003 seconds;
the CET broadcast the exact date at 214.129 seconds after `sent`. HA then showed
Holidays active ON and Actual holiday end matching the prepared date. This
qualifies local preparation, explicit emission, adoption and observed publication,
but not internal confirmation within the unchanged 120-second window.

The owner's subsequent Stop holidays emitted the existing stop payload once,
with a CRC-valid UART echo, and ended `unconfirmed` at 120.009 seconds. The owner
verified holidays stopped on the IHM without changing it. The CET also broadcast
`00 ff ff ff ff ff ff` at 269.531 seconds after `sent`; HA showed Holidays active
OFF and Actual holiday end missing, while retaining the prepared 18:30 date.
Stop adoption is therefore established by both CET and IHM evidence. The two
post-command returns followed the roughly five-minute spacing already observed
before programming; neither arrived within the confirmation deadline. No observer
parameter writes or research-session openings were performed. Normal acquisition
remained enabled. Payloads, confirmation deadlines and version 0.1.0 were unchanged.

## Clock write validation

The owner reported an active programmed heating window and authorized exactly one
`2070` write with the current Europe/Paris local time. At host
`2026-12-15T11:33:03.156174+01:00`, the typed encoder requested 11:33 on
15 December 2026 (Tuesday), using six VTM + HDA bytes. Temporary firmware had an
empty poll list; read/write sessions were bounded to 90 seconds. No equipment
read, other write or application resend was performed.

Raw RX replay contains exactly one own CRC-valid `31` → `fe` telegram:
`31fe207006210b0f0c021a86`. The transport reported one successful transaction,
zero failures, CRC errors, arbitration losses or dropped events. The 136-record
capture contains 25 complete CRC-valid telegrams and no export gaps.

Firmware returned `unconfirmed` after its existing 30-second confirmation timeout.
Subsequent independent `77` → `fe` broadcasts at host 11:33:33.771306 and
11:33:34.248771 both report the requested date, weekday and 11:33. Their seventh
bytes are respectively `0c` and `00`; these are preserved without inferred meaning.
This establishes matching device-reported clock fields after the six-byte write,
not long-term clock progression, timezone semantics or automatic-sync readiness.
The owner subsequently confirmed that the heater IHM displayed the correct date
and time. Together with the matching broadcasts, this validates this single clock
correction. That trial's firmware result was `unconfirmed`; no confirmation behavior
was changed during that trial.

Both sessions were explicitly closed before restoring the standard locked
firmware, including the requested `BridgeNet gateway` friendly name. The technical
name and entity declarations were unchanged. A subsequent encrypted API observation
verified the renamed device, passive/idle transport and zero active transactions
after reboot. Private full-resolution source:
`captures/raw/stage5-clock-write-01.jsonl`, SHA-256
`58cc6fc791ef8fb585efe67dc524f93d77b16b0a6fd91e3eb0bb037b62836c0b`.
See [minimal wire provenance](captures/README.md#clock-write).

### API and automatic clock confirmation (16 December 2026)

On the Aquanext, firmware `8e52e1a` (version 0.1.0) was tested with normal
acquisition running. The owner authorized a ten-minute clock offset through the
advanced API, followed by automatic restoration after enabling `Sync clock` in
Home Assistant. No firmware change, rebuild or OTA was needed for these trials.

| Path | Device-local time before → requested/adopted | Firmware result | `sent` → `confirmed` |
| --- | --- | --- | --- |
| Advanced `research_write_clock`, Sync clock OFF | 09:00 → 09:10 | `confirmed` | 119 ms |
| Automatic `sync_clock()`, owner enabled Sync clock in HA | 09:12 → 09:02 | `confirmed` | 119 ms |

Both trials were on 16 December 2026, Wednesday, with Home Assistant's dynamic
Europe/Paris winter rules. Each private capture replays exactly one own CRC-valid
`31` → `fe` `2070` write: payload `0a09100c031a` for the offset and
`0209100c031a` for restoration. Each was followed by an independent CRC-valid
`77` → `fe` broadcast with the same six calendar bytes and an extra `0c` byte.
The firmware emitted `accepted`, `sent`, then `confirmed`; the native automatic
path uses `control_result` for admission and `write_result` for completion.
The delays above come from firmware millisecond counters, not host log-delivery
times or physical electrical measurements.

The current `AquanextProfile::confirms()` requires source `77`, destination `fe`,
the matching command and an exact match of the six requested calendar bytes;
it accepts the device's extra trailing byte. The successful send alone did not
confirm either operation. The earlier unconfirmed trial above is not reproduced
with this firmware, so no confirmation criterion or timeout was changed.

For the advanced write, the API observer first verified Sync clock OFF and a
fresh passive clock. Research and write sessions were bounded to 120 and 90
seconds, respectively, and explicitly closed after the result; normal acquisition
was resumed. The owner confirmed the +10-minute state on the heater IHM, then
enabled Sync clock in HA. The automatic observer opened neither authorization
window and sent no equipment command. At the next scheduled check, the existing
synchronization policy restored the clock. The published Device clock returned
to `2026-12-16T08:02:00Z`, and the owner confirmed the restored time on the IHM.
Sync clock was left ON as selected by the owner.

Final diagnostics showed normal acquisition active, both research/write windows
closed, no wedged transport, zero failed transactions, CRC errors or dropped
events. Both captures have no export gap. This qualifies confirmation of these
two `2070` paths under the observed conditions; it does not qualify `2071`, DST
transition hardware behavior or every clock error path. Minimal evidence and
private source hashes are in [capture provenance](captures/README.md#clock-confirmation).

### Clock publication diagnosis

After the locked OTA, Home Assistant reported `Device clock` as `unknown` since
2026-12-15 10:34:18 UTC. The gateway reboot changed its recorded boot ID, and
the clock observation slot is RAM-only. A reboot therefore clears the previous
clock observation. Its configured 120-second freshness limit would also expire
an observation without a subsequent broadcast; neither condition invalidates the
successful correction of the heater's own clock.

A later 32-second passive API/log observation received 12 frame callbacks,
including a CRC-valid `77` → `fe` `2070` with payload `330b0f0c021a00`:
2026-12-15 11:51, Tuesday, trailing byte `00`. Despite this fresh valid clock
frame, the native API only reported `missing_state=true`, with no subsequent
valid clock state. HA's timestamp metadata was correct. Transport remained
passive/idle with zero own transactions, zero UART TX events and no export gaps.
Thus absence of a new broadcast does not explain the persistent unknown state.

The publication conversion mixes libc `mktime()` with ESPHome's embedded
`localtime_r()` override. In the pinned ESPHome version, generated configuration
calls `time::set_global_tz()` with the parsed Europe/Paris timezone, without
configuring libc's `TZ`. The two conversions therefore use different timezone
state; the date round-trip fails and `local_timestamp()` returns an empty value,
which clears the entity. Holiday-end timestamps use the same conversion.

An offline host reproduction using the pinned generated ESPHome
`time/posix_tz.cpp`, its embedded `localtime_r()` override and the generated Paris
timezone reproduces the empty timestamp. The earlier host publication tests set
libc `TZ` and used libc for both conversions, so they missed this mismatch. The
same captured clock fields publish correctly under that host-only configuration.
This isolates a publication defect rather than failed heater clock adoption.
No firmware fix or OTA was applied during this investigation. Correction must
use the parsed ESPHome timezone consistently and preserve DST gap/ambiguity checks.

Private source: `captures/raw/clock-publication-passive-01.jsonl`, SHA-256
`9195c2c05fd02fde3864e77c8b43767e93c9bf0f4fcc7dd85649e5d92b240bc0`;
detailed API metadata and analysis remain in
`.esphome/clock-publication-passive-analysis.json`.
No session was armed and no bus query or write was sent.

### Corrected publication and standard acquisition

The owner prioritized completion of read-only publication before further writes.
The integrated firmware fixes timestamp conversion using ESPHome's parsed
timezone for both candidate offsets and round-trip calendar validation. Tests
linking the pinned embedded timezone implementation cover winter/summer offsets,
DST gaps and repeated hours, invalid dates and the observed seven-byte clock
payloads, with libc left in UTC. These are software checks, not hardware evidence
for unobserved active holiday dates.

HA publication now retains the last valid value independently of operational
freshness, including after invalid observations or read failures. Each valid
passive clock observation publishes immediately, including repeated timestamps.
Readable mode labels are applied only at publication; entity identities are
unchanged. See the [architecture rule](../docs/architecture.md#last-valid-publication-versus-operational-freshness).

One bounded hardware session reused the exact standard YAML acquisition profile
and 150-second active observation from stage 5. Poll tuples, intervals, passive
preference, five-second minimum spacing, queue policy and disabled grouping were
unchanged. Only read capability was temporarily enabled; writes remained locked
and no write session was opened. Passive boot was observed for 32 seconds before
arming a 180-second read session, explicitly closed after the observation and
transport drain. This was a publication check of the existing profile, not a
discovery or grouping experiment.

All 22 allowlisted registers were acquired. Fourteen temperature API values
matched their cached signed-tenths values within float precision. The API retained
the same 19 business and ten gateway entity identities. Sixteen business states
were populated: the fourteen temperatures, the readable current mode and the
clock. Error, holiday-active and holiday-end data were not observed in that window.

All 25 own transactions succeeded: 19 `2000` and six `2001` reads, with no other
own command, write intent or write-session event. Replay retained 98 complete
CRC-valid telegrams; firmware reported zero transaction failures, CRC errors,
arbitration losses, dropped events or export gaps. The final transport state was
passive, idle and not wedged. Cache entries older than acquisition `max_age`
remained marked stale internally while valid temperature publications remained
available. Acquisition startup timing remains qualified by the existing stage 5
record; this trial does not change or guarantee all nominal intervals.

Ten passive `77` → `fe` `2070` broadcasts each produced a matching UTC native API
timestamp, including repeated clock fields. The initial subscription snapshot is
excluded. Observed inter-arrival times were 19.079–20.204 seconds (median 20.075)
over roughly three minutes. This establishes that cadence for this installation
and window after the clock correction, not a universal or boot-time guarantee.
The former 120-second entity expiration would span about six observed periods,
but it is removed under the last-valid-publication rule; no acquisition or
automatic-decision freshness threshold is inferred from this short observation.

Private source: `captures/raw/stage6-reads-01.jsonl`, SHA-256
`c088f8b684b714d44c37c5ea0322c38deeb3a1e7d0b0fd6b98d4dc76c7f929b4`.
See [clock publication excerpts](captures/README.md#corrected-passive-clock-publication).
The default locked source configuration was restored after the session.

A later passive subscription on the same gateway boot found all 14 temperature
API values still matching their last valid cached samples. Thirteen samples were
about 4.36–4.38 hours old; the passive current target remained recently observed.
All 22 acquisition-profile cache entries were stale at the diagnostic 60-second
threshold, while their published values remained available. The own transaction
count was still 25, with passive/idle transport and no new UART TX. This was an
observation of naturally elapsed time, not an additional acquisition session or
an endurance prerequisite. Source: private
`captures/raw/stage6-retained-passive-01.jsonl`, SHA-256
`2cfdf2cca1483f595347111f099bca84ba8f36d7636549cee2d84215c0a75ab2`.
The native API now reported Holidays active false with Holiday end missing; the
triggering holiday frame was outside the retained windows, so no additional
holiday payload fixture or active-date hardware validation is claimed.

The owner manually confirmed all 14 temperature/thermal-parameter entities as
available and coherent, the readable `Off` mode, the correct Device clock changing
each minute, and Holidays active `Off`. Error code and Holiday end remained
unknown. Repeated clock broadcasts can publish the same minute timestamp; the
owner's minute-level display observation is consistent with the raw/API record.
No complete hardware qualification of the unobserved error or active-holiday-date
paths is claimed. The final encrypted OTA restored both default configuration
locks after these owner checks. A minimal post-OTA API check verified the expected
device, passive/idle transport and zero active transactions on the new boot.
No acquisition session was reopened. Gateway reboot clears the RAM-only observed
values; subsequent passive observations repopulate them normally.

### Continuous normal acquisition

The owner authorized retaining the standard acquisition profile in normal
operation, with durable read/write capabilities and separate bounded research
and write windows. A single OTA enabled this policy. No poll tuple, interval,
freshness setting, queue deadline, transaction spacing, grouping configuration,
transport revision, entity identity or version changed. Component defaults remain
passive; gateway.yaml explicitly enables continuous acquisition. Both authorization
windows start closed. Current behavior is described in
[configuration](../docs/configuration.md#acquisition-and-authorization).

Simulated component lifecycle tests verify automatic reads beyond 300 seconds
without renewal; rejection of explicit research reads and writes without their
windows; expiry alongside an in-flight/shared normal poll; write confirmation
while normal polling is configured; pause/drain/resume with the existing spacing;
and persistent address-conflict/transport-deadline vetoes. These software tests do
not establish hardware coexistence of parameter writes and continuous polling.

Two successive API observations on one hardware boot verified normal acquisition
without opening a research session during the initial observation. The first
and last initial-observation snapshots were 214.411 seconds apart, with the own
transaction counter increasing from 3 to 37 and both windows closed. The observer
then disconnected; the second connection found normal acquisition still running.
The greater-than-300-second boundary is covered by the simulated test, not claimed
from this shorter hardware observation.

The second observation opened an empty two-second research session. Its expiry
left normal acquisition running with both windows closed. Closing the already
closed write window also preserved normal reads. Explicit `session 0` reached
passive/idle state; the counter remained 38 during a ten-second passive capture,
with no gateway UART TX. `resume` restored normal reads, increasing the counter to
39 without arming either window. Normal acquisition was left running; no further
OTA or session renewal was needed.

All 39 own transactions since boot succeeded, with zero final failures, CRC
errors, arbitration losses, dropped events or export gaps. The two captures retain
36 complete own requests, all allowlisted `2000`/`2001` reads; the initial snapshot
already counted three transactions before attachment. Replay has 125 complete
CRC-valid telegrams and one boundary fragment, so full raw equivalence across
attachments is not claimed. No write intent, write-window opening or own parameter
write was observed.

Seven temperature registers had later request-start intervals of 60.099–60.114
seconds after initial intervals around 75.15 seconds. The dome register had only
its initial repeated interval in this window. These are software admission
timings; they do not prove physical sample timing or uniform cadence under all
loads. Five-minute user-parameter repetition and hourly installer repetition were
not observed here. Existing startup/mixed-load qualifications remain in force.

Private full-resolution sources:

| Source | SHA-256 |
|---|---|
| `captures/raw/continuous-acquisition-01.jsonl` | `55402f2e94980b55ed9c2b0022190c742817246dabd61eaa3a91c6e9db622fab` |
| `captures/raw/continuous-acquisition-controls-01.jsonl` | `dad808e1eb2858c29b235031810d21c3010c897788ab2a91b9c32fa7c09147c5` |

See [lifecycle excerpts](captures/README.md#continuous-acquisition-lifecycle).

## Read-only native API publication (stage 6)

The read-only publisher was deployed with the existing default read/write locks,
grouping disabled and the acquisition profile unchanged. No session was armed and
no equipment query or write was sent. The encrypted API advertised the main
BridgeNet Gateway plus Aquanext with relation `via`: 19 original read-only
business entities and ten gateway diagnostics. No number/select/switch/button or
provisional mirror of a future control was listed.

A 72-second API/log observation retained 21 complete raw telegrams and 21 frame
callbacks, no TX or export gap, and zero transaction/CRC/arbitration/drop counters.
The current target sensor's two regular reports were 60.005640 s apart while raw
frames continued between them. The initial subscription snapshot is not counted
as a periodic publication. Current heating mode produced one initial state and
no duplicate reports during this window. These observations do not test every
possible discrete transition; those paths also have simulated-transport coverage.
The upper tank temperature was missing/unknown under the read lock, not zero or
a stale synthetic value. The unobserved holiday state also remained missing.

Source and minimal API reports: [capture provenance](captures/README.md#read-only-api-publication).

The owner subsequently confirmed both devices and their `via` relationship by
manual inspection in Home Assistant. This does not qualify every entity state or
transition. Clock correction evidence is recorded separately above; holiday and
error paths remain unqualified.
API metadata, device information and detailed reports remain private under
`.esphome/stage6-*.json`. This validates native API declarations and observed
publication; the device registry display has the separate owner confirmation above.
The gateway was not found by name in the connected HA device search before OTA;
no HA integration/config entry was created or modified by this task.

### Antibacterial-cycle observation

After the clock trial, the owner reported an antibacterial cycle following a
heater restart, with the resistance-heater icon active on the heater IHM and
`heat_pump_and_element_1` displayed in Home Assistant. This is owner-observed
agreement between the element indication and the published current-heating-mode
label, not a new commanded-mode experiment. The restart/cycle relationship is an
owner report; no causal link to the ESP32 OTA is established.

The icon supports the presence of an element indication in this state. It does
not independently identify element 1 versus element 2, prove simultaneous heat
pump operation or resolve the composite subregister semantics. No independent
electrical measurement was consulted, and no new read or write was performed for
this observation. Other mode labels and transitions remain unqualified.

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
qualification criteria remain in [energy research](protocol.md#native-lifetime-energy-candidates).

## Additional research observations, 16 December 2026

The owner-supplied snapshot extends the local temperature and counter notes with
schedule captures, history/identity responses and further positive/negative reads.
Canonical raw responses and their interpretations are consolidated in the
[protocol record](protocol.md#native-lifetime-energy-candidates), with
[provenance limits](README.md#december-2026-consolidation). No hardware validation
was repeated during this documentation work. Candidate read values do not qualify
standard-profile entities or write support.

The earlier local notes called the `63a0` dome comparison unverified; the snapshot
reports a matching local dome reading at that instant. This strengthens a
single-sample correlation, not physical sensor identification or validation
against an AquaNext cloud account. The existing counter observation agrees with
the snapshot's raw DA words and exact additive identity; its 10 kJ/count scale
remains a hypothesis pending differential calibration.
