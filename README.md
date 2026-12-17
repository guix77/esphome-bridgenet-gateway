# ESPHome BridgeNet gateway

Connect BridgeNet/eBUS equipment to Home Assistant through an ESPHome gateway.
Read measurements and operating states, and control supported equipment locally
without ebusd, MQTT or a cloud service.

## Get started

1. Check the supported device and adapter below.
2. Follow the [installation guide](docs/installation.md) to install the ESPHome package.
3. Add the gateway to Home Assistant and see the [daily-use guide](docs/usage.md).

Version **0.1.0** supports ESPHome packages and a Standard Aquanext
[Web installer](https://guix77.github.io/esphome-bridgenet-gateway/), available after
a tagged release is published. Packages also support the optional Developer
extension. See [configuration](docs/configuration.md) and
[Home Assistant entities](docs/entities.md) for available settings and controls.

## Supported devices

### Chaffoteaux Aquanext Split Inverter

Tested on the **270 L** model with an **ebusd Adapter v5 C6 Stick**.
The gateway and water heater appear as separate devices in Home Assistant.

Available features include temperatures, energy counters, heating modes, Boost,
setpoints, weekly schedule display, holidays and diagnostics. See the
[entity reference](docs/entities.md) for defaults and limitations.

## Advanced use and contributions

- [Documentation](docs/README.md) — user guides and developer references.
- [Developer extension](docs/developer.md) — optional diagnostics and protocol tools.
- [Contribute](docs/development.md) — local development and contribution guidance.
- [Research](research/README.md) — protocol findings, device observations and open questions.
- [Remaining work](TODO.md) and [changelog](CHANGELOG.md).

Licensed under [GPL v3](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md)
for attribution.
