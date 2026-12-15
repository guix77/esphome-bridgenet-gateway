# Original Aquanext reference

These four original files were supplied by the owner as the functional baseline
for the Chaffoteaux Aquanext Split Inverter integration:

- [aquanext.csv](ebusd/config/aquanext.csv): ebusd registers, commands, names,
  types, options, commented hypotheses and captured example layouts.
- [_templates.csv](ebusd/config/_templates.csv): shared types and original error
  table with its Hybrid/Nimbus and device-specific applicability warning.
- [mqtt.yaml](home-assistant/mqtt.yaml): the existing HA entity contract.
- [docker-compose.yml](ebusd/docker-compose.yml): historical ebusd/MQTT/Nestor
  deployment context; do not execute it for this gateway.

The HA file describes 29 entities: 18 sensors, four switches, three numbers,
two selects, one binary sensor and one button. CSV operations also include clock
and holidays beyond that entity list. Names, categories, defaults, units, option
values, bounds and original write families form the migration contract.

All four files are retained byte-for-byte, including French labels, exact
identifiers, templates and comments: translating them would alter the original
contract or evidence. No new runtime French text is introduced elsewhere. Their
existing source acknowledgements remain intact; see [third-party notices](../THIRD_PARTY_NOTICES.md)
for the project licence and upstream provenance. Owner supply does not establish
that every inherited register interpretation is experimentally verified.

Do not replace this baseline with a Nimbus catalogue. Protocol qualifications and
open questions belong in [research](../research/protocol.md), not in silent edits
to the reference. This gateway does not currently execute these files at runtime.
