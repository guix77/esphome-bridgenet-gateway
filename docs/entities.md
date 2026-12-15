# Read-only Home Assistant entities

The main ESPHome device is **BridgeNet Gateway** (with its existing per-unit name
suffix). **Aquanext** is one additional device using `relation: via`, not `child`.
The pinned ESPHome device schema provides name/ID/area/relation only; no global
Chaffoteaux manufacturer override is applied to the ESP32 gateway.
Entity declarations and metadata are in gateway.yaml under `bridgenet.entities`.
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
| Device clock | Passive `2070`, VTM + HDA | Timestamp on change; diagnostic; unknown until a valid observation |
| Holiday end / active | Passive `2071` | Timestamp and binary state on change; end is unknown while inactive |

Outdoor temperature is diagnostic. The four refrigerant and five installer
entities retain their original disabled-by-default status. These remain Aquanext
entities: category `diagnostic` does not turn equipment data into gateway data.
Unrecognized error codes remain numeric. Labels in error_labels.h preserve the
original reference table (verified by a contract check); its Hybrid/Nimbus origin
and device-specific applicability do not establish Aquanext hardware validation.

All names are English, with stable semantic keys. Native ESPHome identity is not
the old MQTT unique ID: automatic history/entity-ID migration is not assumed.

## Gateway diagnostics

The gateway owns CRC errors, arbitration losses, failed transactions, capture
drops, free/minimum heap, largest heap block, passive mode, transport-wedged and
address-conflict states. They reuse current hub/cache diagnostics, not another
acquisition path. Numeric diagnostics publish every minute; booleans on change.
Counters use zero decimal places and `total_increasing`; heap sizes use bytes,
`data_size` and `measurement`. All are diagnostic entities.

## Acquisition, freshness and publication

Acquisition intervals, sessions, allowlists and both default locks are unchanged.
Neither an HA connection nor a publication tick queues an equipment read. Device
clock observation does not synchronize the heater. The standard Home Assistant
time component supplies timezone configuration for rendering, not heater writes.

Every valid bus observation still updates the shared cache immediately and raw
research capture retains its full resolution. Publication selects the latest
value at the minute boundary; it never averages or down-samples the cache.
Initial/recovered valid states publish immediately; subsequent temperature values
are spaced by 60 seconds. Discrete states are compared with the last published
state and sent only on initial validity, value change or validity change.

`max_age` is configurable per entity, independent of acquisition intervals.
Defaults are 180 s for temperatures, two hours for installer parameters/error,
120 s for mode/clock and ten minutes for holidays. These are explicit presentation
freshness policies, not newly measured broadcast periods. Expiration is checked
without needing a new packet. Never-observed, unavailable, invalid and expired
values are sent as missing state through the native API, not as zero or `off`.
Malformed register lists cannot refresh an earlier valid observation; it remains
subject to its original age limit. Last raw observations remain in the cache.

Local device dates use the configured timezone (`Europe/Paris` in gateway.yaml),
including the offset applicable to the observed date. Invalid calendar values,
nonexistent spring hours and ambiguous autumn hours remain unknown rather than
receiving today's offset. No date or heater clock value is invented from the host
clock. Gateway connectivity alone does not establish equipment data freshness.

The publication layer in publication.cpp reads the existing register cache and
three bounded shared raw-message slots (`2004`, `2070`, `2071`). It never parses
its own exported logs or introduces a second scheduler. Device/business metadata
and unknown-state handling need to be checked in HA after pairing; API validation
alone is not a claim about a particular HA frontend's presentation.
