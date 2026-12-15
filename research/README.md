# Research

- [Protocol](protocol.md): framing/decoder evidence, transport limitations,
  Aquanext-specific questions and negative or unverified results.
- [Hardware validation](hardware-validation.md): the tested unit, off-bus checks,
  passive reception, active-read experiments and decoder OTA validation. The
  [owner IHM inventory](hardware-validation.md#owner-ihm-inventory) records menu
  observations, heater software versions and register-mapping confidence.
- [Capture excerpts](captures/README.md): minimal reproducible public evidence.

These are evidence records, not deployment instructions. Use [docs](../docs/README.md)
for current operation and [TODO](../TODO.md) for remaining implementation work.

## Consolidation provenance

This research consolidates the initial audit, findings, installation and stage
1–4 reports previously under docs/. Their original wording, historical plans,
routine build/test results and machine-specific context remain recoverable from
commit `a17ac76`, for example:

```sh
git show a17ac76:docs/audit-2026-12-14.md
git show a17ac76:docs/stage3.md
```

The consolidated English text preserves observed numbers and limitations while
removing superseded plans and duplicate operational instructions. Original CSV,
HA templates, hex, identifiers and private captures are not translated or edited.
No new hardware experiment was performed for this reorganization.

## Sources

| Source | Inspected revision / evidence | Use |
|---|---|---|
| [CommunityFirmware/esphome-ebus](https://github.com/CommunityFirmware/esphome-ebus) | `05f3c9617dd7267bcb0e83d292aa50e46b3e964c` | Unmodified transport; framing and callback inspection |
| [koszoaron/ebusd-ariston-nimbus](https://github.com/koszoaron/ebusd-ariston-nimbus) | `52e54c7a52411048d5a8c6ab6e3935a4fa179159` | Framing/register decoder adaptations, public historical fixtures and external device observations |
| [ysard/ebusd_configuration_chaffoteaux_bridgenet](https://github.com/ysard/ebusd_configuration_chaffoteaux_bridgenet) | `48a335b821d93f58d31709c80bf22ac30d5df53b` | BridgeNet command research and historical context |
| [Ariston eBUS community thread, page 21](https://community.home-assistant.io/t/ariston-group-integration-via-ebusd/738887?page=21) | Owner messages 419/420, 6 May 2026, as recorded in the initial audit | Aquanext `63a0` and holidays observations |
| [Official Stick documentation](https://adapter.ebusd.eu/v5-c6/stick.en) | Inspected during the initial audit | Pin mapping; not a full electrical schematic |
| [Supplied local reference](../reference/README.md) | Original ebusd/HA files | Aquanext functional contract |

The documentation organization and development principles were inspired by
[guix77/esphome-aldes-usb-gateway](https://github.com/guix77/esphome-aldes-usb-gateway),
particularly its [agent guidelines](https://github.com/guix77/esphome-aldes-usb-gateway/blob/main/AGENTS.md)
(inspected file blob `e35c1f4b004beccbbc298dee7bd78ca06fb0d4c0`). No Aldes device
protocol, firmware implementation or compatibility claims are imported.
For reused source licences and redistribution obligations, see
[THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).
