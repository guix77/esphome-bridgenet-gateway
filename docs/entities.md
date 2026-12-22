# Home Assistant entities

The main ESPHome device is **BridgeNet gateway** (with its existing per-unit name
suffix). **Aquanext** is one additional device using `relation: via`, not `child`.
The pinned ESPHome device schema provides name/ID/area/relation only; no global
Chaffoteaux manufacturer override is applied to the ESP32 gateway.
Business declarations and metadata are in `packages/aquanext/base.yaml` under
`bridgenet_aquanext.entities`; gateway diagnostics use `bridgenet.entities` in
`packages/base.yaml`. bridgenet-gateway.yaml composes these packages.
The original semantic contract remains in [reference](../reference/README.md).

The native ESPHome **Restart** button belongs to the gateway (no `device_id`).
It restarts the ESP32 gateway, not the Aquanext equipment, and is shared by
Standard and Developer through the common base package.

Enablement defaults in this catalogue describe **Standard**. The matching
[Developer package](developer.md#entity-enablement-defaults) enables by default
all entities that Standard disables, without changing their definitions or
acquisitions. Personal YAML overrides and existing HA registry choices still apply.

## Business entities (Aquanext)

The profile exposes native switches (Power, Boost, Preheat, Silent, Antibacterial), two setpoint
numbers and Heating mode / Schedule mode selects. Equipment states come from the
shared bus cache, with the temporary control presentation described below.
Holiday end is a local input for preparing a date, separate from equipment state. Limits retain the qualified wire bounds;
fresh device-reported limits can further restrict a setpoint write. Boost can
return to OFF automatically, including when the tank already exceeds its setpoint.

| HA section | Entities |
|---|---|
| Controls | Boost, Heating mode, Schedule mode, Holiday end, Program holidays, Stop holidays |
| Configuration | Power, Normal temperature setpoint, Reduced temperature setpoint, Preheat, Silent, Antibacterial, Sync clock |

All commands are enabled by default in HA. Enabling an entity does not turn its
switch on; the [Sync clock initial state](#clock-diagnostics-and-synchronization)
is configured separately. Device association and internal
component keys are retained. Antibacterial is a writable switch
(`0b20`) without a redundant observation entity. HA may retain prior registry
choices. When migrating from the former P2 binary sensor, remove that obsolete
entry from the HA entity registry if it remains visible.

Setpoint ranges shown by HA are fixed at 40–75 °C (normal) and 16–54 °C (reduced).
Device-reported limits observed within 60 seconds can further restrict accepted
writes without updating the displayed controls or expanding the profile bounds. P4/P5 remain read-only diagnostics. See the
[API trait limitation](architecture.md#entity-publication).

Power, Boost, Heating mode, Schedule mode, Preheat, Antibacterial and Silent publish
the requested value only after successful transmission. Admission or queuing
alone does not change the displayed state. While confirmation is pending, their
regular template updates use that presentation value rather than the old cache
value. Only a fresh, accepted observation matching the requested register value
confirms the command; an ACK or the previous cached value is insufficient.

The existing `write_confirmation_timeout` (30 seconds by default) bounds that
wait. On timeout, cancellation or failure, the display returns to the latest real
observation, or unknown if none exists. Contradictory observations update this
rollback state without replacing the pending display; late observations remain
usable after timeout. Invalid values and untrusted sources retain the existing
rejection rules. Protocol caches are never populated with requested values.
The existing single write slot and verification read are unchanged; there is no
automatic command resend. Setpoint numbers and holiday behavior are
unchanged.

Holiday end retains its existing native ESPHome date/time identity. It prepares a
local date/time with minute resolution and publishes each valid edit immediately,
so HA can reconstruct successive date and time changes. Editing never writes to
the bus or changes Holidays active. Program holidays sends one snapshot of the
complete prepared date using flag `0`; Stop holidays sends the existing cancel
command. Preparation remains editable during confirmation, without automatically
sending the new draft. Unedited input may initialize from an observed date; once
edited, it is retained until reboot and is not overwritten or cleared by bus
observations. DST gaps, ambiguous local hours and nonzero seconds are rejected;
no default return date is invented.

After successful holiday emission, Holidays active and Actual holiday end show
an optimistic activation/date or stop/cleared date. A matching CET observation
confirms it. If no confirmation arrives within 360 seconds, publication returns
to the latest real observation, or unknown if none exists. Contradictory CET
observations update that rollback state; late observations remain usable normally.
Optimism never changes protocol caches or the prepared Holiday end. The latter
remains available for another explicit Program holidays action.

| Group | Source | Publication / metadata |
|---|---|---|
| Dome, upper/lower tank, outdoor and refrigerant temperatures | Existing `2000` cache entries | °C, temperature, measurement, one decimal; latest usable value every 60 s |
| Current target temperature | Passive `2010/6147` | Same numeric metadata and 60 s publication; no polling introduced |
| Installer P4/P5/P6/P7/P8/P9/P12 and P3 T ANTB | Profile cache entries | °C, temperature, one decimal, no measurement statistics; diagnostic, disabled by default |
| Installer P10 TANKVOL | `4c2d` | Litres, read-only diagnostic, disabled by default |
| Current heating mode | Coherent `2010` composite `d69a`/`c29a` | Text on change; preserve the reference layout, no independent subregister interpretation |
| Error code | Passive `2004` | Raw decimal code; diagnostic |
| Device clock | Passive `2070`, VTM + HDA | Timestamp on each valid broadcast; diagnostic, disabled by default; unknown until a valid observation |
| Clock out of sync | Passive `2070` compared with HA time | Diagnostic binary sensor, `problem`, disabled by default in Standard; see [clock policy](#clock-diagnostics-and-synchronization) |
| Actual holiday end / Holidays active | Passive `2071`, with temporary post-send optimism | Read-only timestamp and binary state on change; end is cleared while inactive |

Outdoor temperature is diagnostic. The four refrigerant and installer-temperature
entities retain their original disabled-by-default status. These remain Aquanext
entities: category `diagnostic` does not turn equipment data into gateway data.
Error code retains the first byte of passive `77` → `fe` `2004` messages as raw
decimal. Byte `0xff` remains the UCH replacement value and preserves the last valid
state. Hybrid/Nimbus labels are no longer applied to Aquanext. No Aquanext-specific
runtime labels or no-fault byte are qualified: `No error` awaits a documented
no-fault indication; neither silence nor `0` is assumed to mean no fault. Raw
payloads remain available through the Developer extension. Protocol interpretation
is maintained in [error research](../research/topics/aquanext/error/README.md).

All names are English, with stable semantic keys. Native ESPHome identity is not
the old MQTT unique ID: automatic history/entity-ID migration is not assumed.

Installer display names omit the heater's menu-number prefix. Component keys
remain unchanged, and the menu references are retained here for identification:

| Heater menu | HA display name | Internal key |
|---|---|---|
| P3 | Antibacterial temperature | `antibacterial_temperature` |
| P4 | Maximum setpoint | `installer_p4_set_max` |
| P5 | Minimum setpoint | `installer_p5_set_min` |
| P6 | I-M TMIN | `installer_p6_im_tmin` |
| P7 | Maximum heat pump temperature | `installer_p7_tmax_hp` |
| P8 | Minimum air temperature | `installer_p8_tminair` |
| P9 | Heat pump hysteresis | `installer_p9_hyst_hp` |
| P10 | Tank volume | `tank_volume` |
| P12 | PV TSET | `installer_p12_pv_tset` |

These labels apply to both packages; Standard/Developer enablement policies and
acquisitions are unchanged. ESPHome derives API object IDs from entity names;
removing the prefixes can create new HA registry entries. Internal component keys
are preserved, but automatic HA history/entity-ID migration is not assumed.

P6 I-M TMIN (`738e`) and P12 PV TSET (`6e8b`) reuse the installer publisher:
read-only °C values with one decimal, no measurement state class, diagnostic and
disabled by default. They are read at acquisition startup and then hourly, with
passive preference, through the same scheduler/cache as the other installer
parameters. Only valid changes publish; missing or invalid values retain the last
valid state, with unknown state before the first valid reading. Successful reads
do not add installer-write support.

`Antibacterial interval` (installer P32, `712b`) is a read-only diagnostic,
enabled by default in Standard and Developer. Its unit is days (`d`), device
class duration, with no decimals or measurement state class. The shared scheduler
reads `fe/2001` at startup and hourly with passive preference. It adds no write
support. Publication decodes integer days 1–20 from minute values, and the
observed upper-range code 28860 as 30 days. Unexpected codes clear the sensor
state; missing readings retain the last valid state. Before the first valid
reading the state is unknown. See the [owner IHM/bus qualification](../research/topics/aquanext/measurements.md#p32-multi-value-qualification-17-december-2026).

Experimental entities exclusive to Developer are listed in the
[Developer measurement reference](developer.md#experimental-aquanext-measurements).

## Main board firmware version

`Main board firmware version` is the Aquanext main-board version (installer menu
P19), not the gateway's ESPHome version or the HMI version. It is a read-only text
sensor, diagnostic and enabled by default in both Standard and Developer.
Existing Home Assistant entity registry choices remain applicable.

The shared startup-read list sends `2002 / 00 00 00` to `7c` once when normal
acquisition first runs after gateway boot. The profile accepts the known 16-byte
reply layout beginning `00 22 00` and formats bytes 4–6 (indices 3–5) as decimal
version components with leading zeros, e.g. `03.01.02`.

The sensor retains its last valid text in RAM and publishes only valid changes.
HA receives that retained state on reconnection without another bus request.
A gateway reboot clears it and permits a new initial read. Before a valid reply,
or if the single attempt fails, the state stays unknown; there is no periodic
retry or invented version.

## Weekly schedule

`Weekly schedule` is one enabled read-only text sensor on Aquanext, shared by
Standard and Developer. It listens to `77` → `fe` `2051` announcements; no query,
periodic acquisition or write is added. Only the observed 14-byte layout with
second byte 07 and half-hour values 0/5 is accepted. Day indices run Sunday–Saturday;
within each byte the low nibble represents the earlier half-hour.

Examples: `All days: 11h-20h`, `All days: 6h-8h, 11h-20h`, or
`Mon-Fri: 11h-20h; Sat-Sun: 8h-21h`. Equal day schedules are grouped in
Monday–Sunday display order and contiguous normal half-hours become time ranges.
`None` means a fully received day contains no normal-temperature period; it never
stands for missing data. Times are the heater's local wall-clock program.

Publication waits for all 14 distinct morning/afternoon blocks. After each full
reception the collection mask resets, and the previous complete text is retained
until the next full reception. Invalid frames are ignored; startup remains
unknown until a full set arrives. No empty value or duplicate unchanged text is
published. These are accumulated announcements, not a transactionally atomic
snapshot or a guarantee about broadcast timing. Reboot clears this RAM-only state.

The text is truncated to 255 characters, ending in `...` when necessary. Detailed
weekly programs can therefore be incomplete in this display; the heater's actual
program is unaffected. No scheduling input, apply button or production schedule
writer is implemented. Use the heater IHM to edit its program. The existing
Schedule mode control is unchanged, and the heater continues executing its own
program independently of HA.

Protocol findings and validation are kept in [schedule research](../research/topics/aquanext/schedule.md).

## Error history

`Error history` is one read-only Aquanext diagnostic text sensor, disabled by
default in Standard and enabled by default in Developer. It is separate from the
passive active `Error code` sensor. HA registry choices remain applicable.

At acquisition startup, the shared scheduler attempts `2002 / 04 00` through
`04 09` to `7c` once per gateway boot, with the existing five-second transaction
spacing and 180-second queue deadline. These ten requests supplement the existing
main-board identification request; periodic polls, research/write authorization
and generic raw-request restrictions are unchanged. There is no periodic refresh,
retry or request on HA reconnection. No grouped `2002` history request is
established by the existing evidence; the `2000` register-list format does not
establish batching for this command. Disabling the entity in HA does not disable
its startup acquisitions. `session 0` pauses unsent reads and `resume` restores
them without repeating completed attempts. A reboot permits a new acquisition.

A state looks like:

```text
0:046 (2026-12-08) | 1:053 | 2:334 | 3:? | ... | 9:046
```

Indices are the wire request indices, not claimed chronological positions or IHM
slot numbers. Index 9 includes the extra record absent from the inspected IHM
history slots. Only the locally correlated raw identifiers `01a1`, `01b2` and
`01af` are displayed as 046, 053 and 334; other identifiers remain `0xNNNN`
(unsigned little-endian representation). No fault descriptions are inferred.
Dates use the observed year/month/day bytes only when they form a valid date;
missing/invalid dates are omitted, and time/flags/trailing bytes are not decoded.

Valid 11-byte replies with the recorded `ff 00` prefix accumulate privately.
The entity is published once, after all configured startup reads have completed
or failed, including the ten history attempts. It stays unknown throughout
acquisition. Unreceived, failed or malformed entries appear as `?` in that final
aggregate; if none is usable, the whole sensor remains unknown. The final result
is retained in RAM for HA reconnection. Missing data does not mean an empty history or no active fault.
All ten entries fit HA's 255-character state limit, including raw IDs and dates.
Protocol interpretation is documented in [error research](../research/topics/aquanext/error/README.md#error-history-p30).

## Energy counters

All three DA counters belong to Aquanext and use kWh with three decimal places.

| Entity | Low/high words | HA metadata | Default |
|---|---|---|---|
| Total energy | `40da/41da` | `energy`, `state_class: total` | Enabled, ordinary equipment entity |
| Energy counter 1 | `52da/53da` | `energy`, `state_class: total` | Disabled |
| Energy counter 2 | `54da/55da` | `energy`, `state_class: total` | Disabled |

Total energy represents the heater's U7.1 cumulative index. The conversion is
`uint32 / 360` kWh (10 kJ per increment). This is a device-reported index, not an
independently calibrated meter.
The two subcounter assignments remain unknown: neither is labelled heat pump or
resistance. They share the conversion and expose `state_class: total` for
long-term statistics. All three are ordinary equipment entities, without a
diagnostic category. HA registry enablement does not turn their acquisition on
or off.

Each pair is read together every five minutes through the shared scheduler,
independently of optional opportunistic grouping. Two available unsigned LE words
from the same observation are required; the availability mask is not numeric data.
A complete pair is published on initial validity and subsequent raw-count changes.
Partial, malformed or missing data retain the last valid value; initial state is
unknown. Words such as `0x8000` are valid unsigned counter data, not temperature
sentinels. Raw uint32 counts remain exact internally; HA numeric transport uses
ESPHome floating-point values. No derived power integration, software reset,
flash-based accumulation or write command is added.

The observed scale, additive identity and qualification limits are in
[energy research](../research/topics/aquanext/energy.md#native-lifetime-energy-candidates).
No meter reset behavior is inferred from a decrease.

## Control exposure policy

Installer-only parameters are read-only diagnostics, disabled by default in the
standard Aquanext package: P3, P4, P5, P6, P7, P8, P9, P10 and P12. Antibacterial
enablement is a writable configuration switch by owner decision; its temperature
(P3) remains read-only. The experimental bounded write API retains the qualified
P3 writing capability. Functions also accessible in the user interface remain
controllable. Silent uses `0b21`.

An explicit native command (including Program holidays or Stop holidays)
authorizes one typed operation through the existing scheduler, with a 30-second
admission deadline. Confirmation waits 360 seconds for holidays; other commands
retain the configured 30-second default. Preparing Holiday end grants no bus
write authorization. It requires enabled write capability and normal
acquisition. It does not open or extend either research session. Generic API
transactions and experimental typed writes retain their separate bounded read /
write authorization. No parameter writes are sent merely by discovering HA
entities or rebooting the gateway.

## Clock diagnostics and synchronization

`Clock out of sync` is disabled by default in Standard and enabled by default in
Developer. It is checked every 60 seconds independently of Sync clock. It starts
unknown until a comparison is possible or no valid device clock broadcast has
arrived for five minutes after gateway startup. Five minutes without a valid
broadcast also sets an existing state to problem, even without valid HA time.
Otherwise, it compares valid HA time with a valid passive device clock less than
120 seconds old, using the same two-minute tolerance as automatic synchronization.
The comparison uses UTC epoch seconds, the device timezone and elapsed time since
observation. An absolute drift of at least 120 seconds sets problem; only a valid
comparison below that threshold clears it. Between the freshness limit and the
absence timeout, or when HA time is unavailable, the last state is retained.
It publishes only the first result and subsequent state changes. A queued
correction does not clear the diagnostic. The check never requests a bus read or
writes the clock.

`Sync clock` is a local configuration switch, visible in HA and initially ON
when no saved state exists, including in Standard. Its selected state is restored
after reboot; a previously saved OFF remains OFF after an update. Every minute, when ON,
it compares valid HA time with a passive device clock observed within two minutes,
accounting for observation age. An absolute drift of at least 120 seconds permits
one correction using the
[configured local timezone](configuration.md#timezone-and-calendar-conversions),
including DST. Attempts are spaced
by at least five minutes. A second trigger handles missing clock broadcasts:
after five minutes from gateway startup or the last valid device clock broadcast,
it can send HA local time without a drift comparison, provided a message from
the equipment (`77` or `7c`) was received within the last two minutes. Invalid
clock broadcasts do not restart this waiting period. Attempts caused by missing
clock data are limited to one per hour, including when confirmation is absent;
a fresh valid clock restores the ordinary drift comparison. Both triggers require
valid HA time and a ready configured timezone, remain controlled by Sync clock,
and use the same bounded command slot; a matching
post-send `77` → `fe` `2070` observation confirms the write. Holidays use the same
confirmation mechanism for `2071`. A missing confirmation remains `unconfirmed`;
transport success alone is not device adoption. See the
[clock confirmation validation](../research/topics/aquanext/clock.md#api-and-automatic-clock-confirmation-16-december-2026).

A queued automatic correction is rechecked against the live HA clock and latest
equipment observations before transport admission. If it is no longer needed or
the time is invalid, it is cancelled. Otherwise its local target is regenerated
from the current UTC epoch using the configured equipment timezone.

## Enumerated state labels

Publish readable English labels for enumerated Home Assistant states and
select options. Keep protocol values and machine keys in firmware logic; convert
between them and labels only at the entity boundary. Entity IDs and unique IDs
are independent of these labels and must remain unchanged.

| Current heating mode key (internal) | Published state |
|---|---|
| `off` | Off |
| `heat_pump` | Heat pump |
| `heat_pump_and_element_1` | Heat pump + element 1 |
| `heat_pump_and_elements_1_2` | Heat pump + elements 1 & 2 |

Heating-mode options use `Green`, `Comfort`, `Fast`; schedule-mode options use `Schedule`,
`Always on`. Their existing protocol values remain unchanged. Binary entities retain native boolean states;
error codes retain their numeric value; only documented Aquanext labels may be added.
Missing or invalid enum values do not receive a label or replace an earlier valid
state; an entity with no valid observation remains unknown.

Changing a published text state can affect automations that compare its literal
value. Existing current-heating-mode comparisons must use the published labels
after the firmware update that introduces these labels.

## Gateway diagnostics

The gateway owns CRC errors, arbitration losses, failed transactions, capture
drops, free/minimum heap, largest heap block, passive mode, transport-wedged and
address-conflict and Cache saturated states. Cache saturated is a diagnostic
problem indicator, latched until reboot if a new cache entry was refused.
They reuse current hub/cache diagnostics, not another
acquisition path. Numeric diagnostics publish every minute; booleans on change.
Counters use zero decimal places and `total_increasing`; heap sizes use bytes,
`data_size` and `measurement`. All are diagnostic entities.

## Acquisition, freshness and publication

Publication does not itself queue reads or arm research authorization.
Normal acquisition and bounded research/write sessions follow the
[configuration policy](configuration.md#acquisition-and-authorization).
Neither an HA connection nor a publication tick queues an equipment read. Clock observation alone does not synchronize the heater; the optional Sync clock
control is described above.

Every valid bus observation still updates the shared cache immediately and raw
research capture retains its full resolution. Publication selects the latest
value at the minute boundary; it never averages or down-samples the cache.
Initial/recovered valid states publish immediately; subsequent temperature values
are spaced by 60 seconds. Discrete states are compared with the last published
state and sent only on initial validity, value change or validity change.

HA retains the last valid value for every entity in the current gateway boot.
Age, read failure, unavailable values or malformed observations do not clear a
valid publication. Never-observed entities remain unknown. A received holiday
stop explicitly sets Holidays active to false and clears Actual holiday end; this is a
semantic withdrawal, not expiration. Values are not persisted across gateway
reboots. There is no per-entity `max_age` setting.

Internal freshness remains separate: acquisition `max_age`, cache timestamps,
reported-limit age and write-confirmation deadlines still govern whether an
observation can be used internally. Displaying an old value does not refresh it.
Retained presentation and operational freshness are deliberately separate.

Local device dates use ESPHome's parsed, explicitly configured equipment timezone,
including the offset applicable to the observed date. Invalid calendar values,
nonexistent spring hours and ambiguous autumn hours do not replace the last valid
timestamp. No date or heater clock value is invented from the host clock.
Each valid passive `2070` observation publishes Device clock immediately,
including repeated timestamps; extra bytes remain in raw evidence. The observed
clock timestamp is retained, not advanced artificially. Gateway connectivity
alone does not establish equipment data freshness.

The Aquanext publication layer in `components/bridgenet_aquanext/publication.cpp`
reads the existing register cache and
three bounded shared raw-message slots (`2004`, `2070`, `2071`). It never parses
its own exported logs or introduces a second scheduler. Device/business metadata
and unknown-state handling need to be checked in HA after pairing; API validation
alone is not a claim about a particular HA frontend's presentation.
