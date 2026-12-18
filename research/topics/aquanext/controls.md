# Aquanext controls and operating states

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../docs/entities.md).

## Aquanext semantics and original contract

The [supplied reference](../../../reference/README.md) owns names, options, units, bounds
and existing writes; it is not replaced by Nimbus mappings. The small current
validation profile interprets explicit temperature keys only.

The original `d69a` composite definition structurally decomposes into `d69a` and
`c29a`. Preserve the legacy interpretation and raw bytes; independently assigning
physical meaning to each register remains unproven. `da46` is observed but unnamed.
Other retained leads include `ca2a`, `712b`, `7e2b`, `2010/0591`, serial `2031` and
`63a0`; none was newly searched during stage 4.

Bounded reads on 17 December 2026 retained these unresolved control leads:

| ID | Direct read result | Broadcast `2001`/`fe` observation |
|---|---|---|
| `ca2a` | `2000`/`7c`: unavailable; `2001`/`7c`: empty | Matching `200e`, value/min/max 6/3/10 |
| `da46` | `2001`/`7c`: 170, limits 0–255 | Matching candidate |
| `d69a`, `c29a` | `2001`/`7c`: 1 and 0, limits 0–255 | No matching candidate |
| `0591` | `2001`/`7c`: empty | No matching candidate |

The reference's normal/reduced-setpoint suggestion for `ca2a` and the individual
meanings of these IDs remain unverified. Matching broadcasts do not prove query
causality. No writes were sent; sessions were closed and normal acquisition restored.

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
produced matching device broadcasts; see [hardware evidence](clock.md#clock-write-validation).
The holiday reference accepts seven raw bytes: typed encoding preserves the
known active-state/date layout and requires the caller to supply the otherwise
unproven flag. The stop pattern is preserved exactly. Current clock confirmation has [hardware evidence](clock.md#api-and-automatic-clock-confirmation-16-december-2026).
Holiday confirmation is implemented but remains unqualified on hardware;
[date adoption](holidays.md#local-holiday-preparation-and-explicit-programming-16-december-2026)
and firmware confirmation are separate evidence levels.

## SILENT candidate

The [owner IHM inventory](README.md#owner-ihm-inventory) records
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
[authorized generic register trial](#silent-generic-register-trial)
established read/write adoption of `0b21` values `0`/`1` and restoration, with
independent reads. Its correspondence to SILENT still needs IHM correlation;
the standard switch is now implemented for the pending HA/IHM verification.

Private passive sources under `captures/raw/` (no replay performed):

| Source | SHA-256 |
|---|---|
| `silent-ihm-passive-20261215-01.jsonl` | `6f3ad091d4f59302d8e89f5573763ca5cb39128d2f7483216219bc07667ac71b` |
| `silent-ihm-passive-20261215-02.jsonl` | `ea47b6cdbfbf91d0e82eae94f70f198e63d69fffc27d8fb6aff54c89c1b76461` |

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
Minimal wire provenance is in [captures](../../captures/README.md#normal-setpoint-writes).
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
Minimal original bytes are in [capture provenance](../../captures/README.md#reduced-setpoint-writes).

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
See [minimal wire provenance](../../captures/README.md#schedule-mode-writes).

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

### Sustained Boost during heat demand (17 December 2026)

The owner activated Boost from Home Assistant during a heating run. Current
heating mode immediately changed to `Heat pump + elements 1 & 2`. Boost remained
active beyond five minutes and after a gateway restart, with the owner confirming
ON and the resistance indication on the heater IHM. This establishes sustained
ON under the observed heat demand, resolving the earlier transient-activation
question. It does not measure electrical power or establish a universal cutoff
rule. After the energy reading below, the owner switched Boost off and reported that
both the HA switch and heater IHM changed to OFF after approximately five seconds.
This confirms restoration to OFF for this trial. The installed Boost implementation used observed state during this trial.
The subsequent implementation extends the existing optimistic presentation to
Boost as requested by the owner; that presentation change has not been deployed
or hardware-validated in this record.

The owner-reported [energy deltas](energy.md#boost-energy-observation-17-december-2026)
are retained separately from the control observation.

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

## Antibacterial-cycle observation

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


## Optimistic control presentation

On 17 December 2026, the owner accepted the implemented optimistic HA behavior
for Power, Heating mode, Schedule mode, Preheat, Antibacterial and Silent as
validated. This is owner acceptance, not a new instrumented bus trial and not
additional evidence for every timeout/error path. Existing automated checks and
prior write/read-back observations remain distinct. Current presentation behavior
is documented in [entities](../../../docs/entities.md#business-entities-aquanext).

## Silent HA/IHM correlation (17 December 2026)

The owner reported P16/U8 SILENT OFF before the trial. One native HA ON command
was sent, and the owner confirmed ON on the heater IHM. One native HA OFF command
then restored the initial state, and the owner confirmed OFF on the IHM. This
qualifies the existing Silent control's IHM correlation alongside the prior
register read/write evidence. No additional read-back capture or firmware
confirmation timing is claimed; neither command was resent. No research or write
session was opened for these explicitly owner-authorized native HA controls.
