# ESPHome BridgeNet gateway

Connect BridgeNet/eBUS equipment to Home Assistant through an ESPHome gateway.
**One ESP eBUS adapter. Flash it from your browser. Add it to Home Assistant.**

Read measurements and control supported equipment locally through Home Assistant's
built-in ESPHome integration. No ebusd server, MQTT broker, Home Assistant YAML
or custom integration required. No cloud service needed for daily use.

## Get started

1. Check the supported equipment below and follow the
   [installation guide](docs/installation.md#web-installation-standard-aquanext) to
   back up your adapter before flashing.
2. Connect it by USB, open the
   [Web installer](https://guix77.github.io/esphome-bridgenet-gateway/) and configure Wi-Fi.
3. Add the discovered ESPHome device in Home Assistant using its encryption key.
   Sensors and controls appear automatically; see [daily use](docs/usage.md).

The Web installer offers version **0.1.0** Standard Aquanext firmware after a
tagged release is published. If no Web firmware is available, use
[ESPHome packages](docs/installation.md#esphome-packages-installation).

## Supported devices

### Chaffoteaux Aquanext Split Inverter

Tested on the **270 L** model with an **ebusd Adapter v5 C6 Stick**.
The gateway and water heater appear as separate devices in Home Assistant.

Available features include temperatures, energy counters, heating modes, Boost,
setpoints, weekly schedule display, holidays and diagnostics. See the
[entity reference](docs/entities.md) for defaults and limitations.

## Advanced use and contributions

- [ESPHome packages](docs/installation.md#esphome-packages-installation) — customize your firmware.
- [Documentation](docs/README.md) — user guides and developer references.
- [Developer extension](docs/developer.md) — optional diagnostics and protocol tools.
- [Contribute](docs/development.md) — local development and contribution guidance.
- [Research](research/README.md) — protocol findings, device observations and open questions.
- [Remaining work](TODO.md) and [changelog](CHANGELOG.md).

Licensed under [GPL v3](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md)
for attribution.
