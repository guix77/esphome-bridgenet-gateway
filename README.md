# ESPHome BridgeNet gateway

**One ESP eBUS adapter. Flash it from your browser. Add it to Home Assistant.**

Read measurements and control supported BridgeNet equipment locally through Home Assistant's
built-in ESPHome integration. No ebusd server, MQTT broker, Home Assistant YAML
or custom integration required. No cloud service needed for daily use.

## Hardware and compatibility

### Chaffoteaux Aquanext Split Inverter

Tested on the **270 L** model with an **ebusd Adapter v5 C6 Stick**.
The gateway and water heater appear as separate devices in Home Assistant.

Available features include temperatures, energy counters, heating modes, Boost,
setpoints, weekly schedule display, holidays and diagnostics. See the
[entity reference](docs/entities.md) for defaults and limitations.

## Installation

### Web installation (recommended)

Install the gateway directly from your browser, without ESPHome Device Builder or the command line.

**[Open the Web installer](https://guix77.github.io/esphome-bridgenet-gateway/)**

Before flashing, [save the adapter's original firmware](docs/installation.md#first-installation).

### Installation and customization with ESPHome

- [Adopt a gateway installed from the Web](docs/installation.md#adoption-into-esphome)
- [Install directly with ESPHome packages](docs/installation.md#esphome-packages-installation)

## Use and updates

Add the discovered ESPHome device in Home Assistant using its encryption key;
sensors and controls appear automatically. See [daily use](docs/usage.md) and
[firmware updates](docs/installation.md#ordinary-updates).

## Advanced use and development

- [Documentation](docs/README.md) — user guides and developer references.
- [Developer extension](docs/developer.md) — optional diagnostics and protocol tools.
- [Research](research/README.md) — protocol findings, device observations and open questions.
- [Remaining work](TODO.md) and [changelog](CHANGELOG.md).

## License

Licensed under [GPL v3](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md)
for attribution.

## Contribute to the project

### Test your equipment

Share your equipment model, adapter and observations to help qualify compatibility
and improve the gateway in the [compatibility feedback discussion](https://github.com/guix77/esphome-bridgenet-gateway/discussions/1).
See the [development guide](docs/development.md#maintaining-evidence-and-contributions)
for testing and code contributions.

### A question, an observation or a result to share?

Join the [questions and help discussion](https://github.com/guix77/esphome-bridgenet-gateway/discussions/2).
Use [GitHub issues](https://github.com/guix77/esphome-bridgenet-gateway/issues/new/choose)
for reproducible bugs only.

### Support my work

If this gateway is useful to you, you can support my work with a coffee.

<div align="center">

[![Buy Me a Coffee](https://img.shields.io/badge/Buy_Me_a_Coffee-FFDD00?logo=buymeacoffee&logoColor=000000)](https://buymeacoffee.com/guix77)

</div>
