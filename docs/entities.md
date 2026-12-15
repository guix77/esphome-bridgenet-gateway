# Read-only Home Assistant entities

The main ESPHome device is **BridgeNet gateway** (with its existing per-unit name
suffix). **Aquanext** is one additional device using `relation: via`, not `child`.
The pinned ESPHome device schema provides name/ID/area/relation only; no global
Chaffoteaux manufacturer override is applied to the ESP32 gateway.
Business declarations and metadata are in `packages/aquanext.yaml` under
`bridgenet_aquanext.entities`; gateway diagnostics use `bridgenet.entities` in
`packages/standard.yaml`. gateway.yaml composes these packages.
The original semantic contract remains in [reference](../reference/README.md).

## Business entities (Aquanext)

Only the original 18 sensor entities and holiday binary sensor are exposed.
No read-only proxy is created for a future number, select or switch, and the
holiday-stop button is omitted. Their existing register states remain internal
until the definitive command entities are authorized and write-validated.
`Sync clock` remains a TODO, not an exposed switch.

| Group | Source | Publication / metadata |
|---|---|---|
| Dome, upper/lower tank, outdoor and refrigerant temperatures | Existing `2000` cache entries | °C, temperature, measurement, one decimal; latest usable value every 60 s |
| Current target temperature | Passive `2010/6147` | Same numeric metadata and 60 s publication; no polling introduced |
| Installer P4/P5/P7/P8/P9 | Existing `2000` cache entries | °C, temperature, one decimal, no measurement statistics; diagnostic, disabled by default |
| Current heating mode | Coherent `2010` composite `d69a`/`c29a` | Text on change; preserve the reference layout, no independent subregister interpretation |
| Error code | Passive `2004` | Raw decimal code and inherited label when known; diagnostic |
| Device clock | Passive `2070`, VTM + HDA | Timestamp on each valid broadcast; diagnostic; unknown until a valid observation |
| Holiday end / active | Passive `2071` | Timestamp and binary state on change; end is unknown while inactive |

Outdoor temperature is diagnostic. The four refrigerant and five installer
entities retain their original disabled-by-default status. These remain Aquanext
entities: category `diagnostic` does not turn equipment data into gateway data.
Error code currently takes the first byte of passive `77` → `fe` `2004`
messages. Values `0..254` publish decimal `N: label` when the inherited
Hybrid/Nimbus table has a label, otherwise `N`. Byte `0xff` is treated as the UCH
replacement value and retains the last valid state (unknown if never observed).
No `No error` state is implemented; even `0` currently maps to `101-Overtemp`.
Raw payloads are retained independently of the display.

The required future format is `No error` for a documented Aquanext no-fault
indication, otherwise the raw decimal code, with a label only for mappings
specifically documented for Aquanext. Neither that indication nor such mappings
are qualified here: silence, `0` and `0xff` must not be assumed to mean no fault.
Use documentation or naturally observed traffic, without provoking a fault.
The running firmware is unchanged.

All names are English, with stable semantic keys. Native ESPHome identity is not
the old MQTT unique ID: automatic history/entity-ID migration is not assumed.

## Control exposure policy

Parameters accessible exclusively through the installer menu will be exposed as
read-only entities, including T ANTB despite its validated experimental write.
That evidence remains in the [hardware record](../research/hardware-validation.md#antibacterial-temperature-write-validation);
it does not imply a writable HA control. Functions also accessible in the user
menu remain controllable in the HA design, once their bus mapping and writes are
qualified.
SILENT is intended as a future standard HA switch, pending that qualification.

Consider placing installer read-only entities in the standard package as
`diagnostic`, disabled by default, rather than restricting them to the developer
package. This placement remains under consideration; no new entities or packages
are implemented by this decision. The existing five installer sensors already
use diagnostic, disabled-by-default metadata. Menu observations and mapping
confidence are maintained in the [IHM inventory](../research/hardware-validation.md#owner-ihm-inventory).

## Enumerated state labels

Publish readable English labels for enumerated Home Assistant states and future
select options. Keep protocol values and machine keys in firmware logic; convert
between them and labels only at the entity boundary. Entity IDs and unique IDs
are independent of these labels and must remain unchanged.

| Current heating mode key (internal) | Published state |
|---|---|
| `off` | Off |
| `heat_pump` | Heat pump |
| `heat_pump_and_element_1` | Heat pump + element 1 |
| `heat_pump_and_elements_1_2` | Heat pump + elements 1 & 2 |

Apply the same convention when definitive controls are introduced: heating-mode
options use `Green`, `Comfort`, `Fast`; schedule-mode options use `Schedule`,
`Always on`. Their existing protocol values remain unchanged. No provisional
select entities are exposed. Binary entities retain native boolean states;
error codes retain their numeric value and original English reference labels.
Missing or invalid enum values do not receive a label or replace an earlier valid
state; an entity with no valid observation remains unknown.

Changing a published text state can affect automations that compare its literal
value. Existing current-heating-mode comparisons must use the published labels
after the firmware update that introduces these labels.

## Gateway diagnostics

The gateway owns CRC errors, arbitration losses, failed transactions, capture
drops, free/minimum heap, largest heap block, passive mode, transport-wedged and
address-conflict states. They reuse current hub/cache diagnostics, not another
acquisition path. Numeric diagnostics publish every minute; booleans on change.
Counters use zero decimal places and `total_increasing`; heap sizes use bytes,
`data_size` and `measurement`. All are diagnostic entities.

## Acquisition, freshness and publication

The publisher does not alter acquisition intervals, allowlists or authorization.
Normal acquisition and bounded research/write sessions follow the
[configuration policy](configuration.md#acquisition-and-authorization).
Neither an HA connection nor a publication tick queues an equipment read. Device
clock observation does not synchronize the heater. The standard Home Assistant
time component supplies timezone configuration for rendering, not heater writes.

Every valid bus observation still updates the shared cache immediately and raw
research capture retains its full resolution. Publication selects the latest
value at the minute boundary; it never averages or down-samples the cache.
Initial/recovered valid states publish immediately; subsequent temperature values
are spaced by 60 seconds. Discrete states are compared with the last published
state and sent only on initial validity, value change or validity change.

HA retains the last valid value for every entity in the current gateway boot.
Age, read failure, unavailable values or malformed observations do not clear a
valid publication. Never-observed entities remain unknown. A received holiday
stop explicitly sets Holidays active to false and clears Holiday end; this is a
semantic withdrawal, not expiration. Values are not persisted across gateway
reboots. There is no per-entity `max_age` setting.

Internal freshness remains separate: acquisition `max_age`, cache timestamps,
reported-limit age and write-confirmation deadlines still govern whether an
observation can be used internally. Displaying an old value does not refresh it.
See the [architecture rule](architecture.md#last-valid-publication-versus-operational-freshness).

Local device dates use ESPHome's parsed timezone (`Europe/Paris` in gateway.yaml),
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
