# ESPHome BridgeNet gateway

**Connect a Chaffoteaux Aquanext water heater to Home Assistant locally through
BridgeNet/eBUS, using an ESPHome gateway.** Read temperatures, cumulative energy and operating states,
change user settings and prepare holidays without ebusd, MQTT, cloud or Nestor.

Version **0.1.0** provides a Standard package for normal operation and an optional
Developer extension for capture and bounded protocol research. Standard exposes
no research API. The gateway and Aquanext equipment appear as separate ESPHome
devices linked with `relation: via`.

## Verified compatibility and hardware

Hardware validation covers one **Chaffoteaux Aquanext Split Inverter 270 L** with
an **ebusd Adapter v5 C6 Stick** (ESP32-C6FH4 revision 0.2, 4 MiB flash).
Other BridgeNet equipment and adapter revisions are unverified. Historical Nimbus
replays are protocol evidence, not hardware compatibility.
See the [qualification summary and evidence](research/topics/aquanext/README.md#qualification-summary)
for the tested functions and limits.

## Installation and use

- **[Install with ESPHome packages](docs/installation.md#esphome-packages-installation)**:
  Standard and the optional Developer extension are available at `v0.1.0`.
- **Web installation is coming later**; no browser installer is provided yet.
- [Daily use](docs/usage.md), [configuration](docs/configuration.md) and
  [Home Assistant entities](docs/entities.md).
- [Developer extension](docs/developer.md): explicit research tools and authorization.

You need the Stick, access to eBUS, Wi-Fi/LAN, a USB data cable for the first
installation and an ESPHome build environment. Follow the
[installation prerequisites and recovery procedure](docs/installation.md) before
connecting hardware. Ordinary updates use encrypted OTA.

## Documentation and development

- [Documentation index](docs/README.md), [architecture](docs/architecture.md) and
  [local development](docs/development.md).
- [Research](research/README.md): protocol evidence, hypotheses, captures and
  technical validations; [original functional reference](reference/README.md).
- [Remaining work](TODO.md), [changelog](CHANGELOG.md), [GPL v3](LICENSE) and
  [third-party notices](THIRD_PARTY_NOTICES.md).
