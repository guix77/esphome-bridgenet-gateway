# Installation, updates and recovery

ESPHome packages support Standard and its optional Developer extension. The
configurations below reference **v0.1.4** and require that tag to be published.
The Web installer distributes Standard Aquanext only.
Use packages to add Developer or customize your configuration.

## Prerequisites

The supported reference hardware is the **[ebusd Adapter v5 C6 Stick](https://www.elecrow.com/ebus-adapter-stick-c6.html)** and the
currently qualified equipment is the **Chaffoteaux Aquanext Split Inverter 270 L**.
Other adapters and equipment are unverified; see the
[hardware qualification record](../research/topics/aquanext/README.md#qualification-summary).
You need an eBUS connection, Wi-Fi/LAN access, a USB data cable for initial
installation/recovery and ESPHome **2026.11.0**. The component requires ESP-IDF
and the board/framework settings supplied by the package.

Use your existing ESPHome build environment. The repository's supported local
workflow uses macOS, Colima, pinned Docker Compose, uv and native esptool 5.7.0;
see [development](development.md#local-checkout). It needs no Dashboard or add-on.
Do not use the historical Compose file under `reference/`.

## Web installation (Standard Aquanext)

Open the [Web installer](https://guix77.github.io/esphome-bridgenet-gateway/) in a
desktop browser supporting Web Serial, such as Chrome or Edge. It offers only
published firmware for the ESP32-C6 Stick. If no release is available, use the
package installation below.

Back up the original adapter firmware using the recovery procedure before the
first installation. Connect the Stick with a USB data cable, choose Connect and
install, and configure Wi-Fi when prompted. Add the discovered ESPHome device in
Home Assistant and retain its provisioned API encryption key. The same key
protects native OTA. USB installation replaces the existing adapter firmware.

The stock image exposes a Firmware update entity for subsequent HTTPS updates.
### Adoption into ESPHome

For personal changes or Developer, adopt the device in ESPHome Device Builder
and add the Developer package as described in its guide. Customized builds leave
the stock update channel. Never install a stock image over a customized build
unless you intend to replace those changes.

## ESPHome packages installation

Create a personal `bridgenet-gateway.yaml` in your ESPHome configuration directory:

```yaml
packages:
  gateway: github://guix77/esphome-bridgenet-gateway/packages/aquanext/base.yaml@v0.1.4

wifi:
  ssid: !secret wifi_ssid
  password: !secret wifi_password

api:
  encryption:
    key: !secret api_encryption_key
```

This selects **Standard**: Aquanext observations, user controls, diagnostics and
normal acquisition, with no research API. The package supplies the reference-board
configuration and components pinned to the same release. Keep all project packages
and any explicit `component_source` override on one reference when upgrading.
Names, bus settings and acquisition policy are described in [configuration](configuration.md).

Copy the three-key layout from [secrets.yaml.example](../secrets.yaml.example)
into private `secrets.yaml` next to your YAML and supply Wi-Fi credentials and a
unique API encryption key. Preserve the existing key when updating an installed
gateway. Native OTA shares that API key; do not add an OTA password. Keep the
personal configuration, secrets and firmware private.

If you are working inside this repository, keep the tracked
`bridgenet-gateway.yaml` unchanged and use ignored `bridgenet-gateway.local.yaml`
for your personal package configuration or local overrides. Use the same
`--config-file` selection for the repository's build/verification/update commands.
The [local development guide](development.md#local-checkout) explains both sources.

Validate and compile before installation. Follow the off-bus procedure below
for a new adapter, or [ordinary updates](#ordinary-updates) for an installed one.
After installation, pair the gateway with Home Assistant's ESPHome integration
using its API key; see [daily use](usage.md).

For capture, research or additional experimental measurements, add the explicit
[Developer extension](developer.md#install-the-extension) to this same YAML.
Developer is not required for normal controls or the optional Sync clock switch.

## First installation

For off-bus commissioning, build with `continuous_acquisition: false`,
`allow_active_reads: false` and `allow_writes: false`. Add this temporary override
to the personal YAML before the first build:

```yaml
bridgenet:
  continuous_acquisition: false
  allow_active_reads: false
  allow_writes: false
```

The Standard package normally enables acquisition; its automatic reads are not
the commissioning configuration. Remove this override and install a normal build
by an authorized OTA only after the passive checks below.

Keep the eBUS disconnected. Preserve an original full-flash backup and its SHA-256
file in ignored backups/ before replacing an adapter's firmware. Never overwrite
that backup. Do not copy another device's firmware or credentials.

Compile a factory image with your ESPHome environment. In the repository's local
workflow, follow [build and verification](development.md#firmware-build-and-verification)
and use the factory image identified by its private verification manifest. Confirm
chip model, flash size, protections and the actual USB port without changing
any eFuses. Close serial monitors. Enter bootloader by holding the Stick button
while connecting USB. The following port is an example, not a discovery rule:

```sh
esptool --chip esp32c6 --port /dev/cu.usbmodem101 write-flash 0x0 .esphome/build/bridgenet-gateway/build/firmware.factory.bin
esptool --chip esp32c6 --port /dev/cu.usbmodem101 verify-flash 0x0 .esphome/build/bridgenet-gateway/build/firmware.factory.bin
```

A successful write is not a successful boot. If the ROM stays in download mode,
disconnect/reconnect USB without holding the button. Verify boot, encrypted API,
passive mode and TX idle behavior off bus before connecting eBUS. Software pad
observations do not establish analog voltage or boot-transient behavior.
After connection, check reception counters; a short passive capture requires Developer.

## Ordinary updates

Rebuild your personal configuration when updating package references or options;
package installations use your own builds and do not offer a stock Web update
channel. Validate and compile separately from deployment.

For the repository's local workflow, use Docker CLI OTA after successful build
verification:

```sh
python3 tools/dev.py ota --host 192.0.2.10
python3 tools/dev.py logs --host 192.0.2.10
```

Replace the documentation IP with the device's explicit LAN IP and resolve it
again if DHCP changes; a private checkout may retain local metadata under
`.esphome/`. API uses TCP 6053 and OTA TCP 3232. Do not depend on mDNS through
the container VM or change the global Docker context. USB is for recovery after
initial installation. Never use `esphome run` or combine compile and upload.
If using `bridgenet-gateway.local.yaml`, append
`--config-file bridgenet-gateway.local.yaml` to both commands and use the same
selection for the preceding build and verification.

Verify encrypted API identity and acquisition diagnostics after updating. Developer
session behavior is documented in its [guide](developer.md#authorization-and-session-lifecycle).

## Original firmware recovery

This restores the adapter, not the water heater. It requires authorization and
the original backup. Disconnect eBUS, close serial monitors, confirm the current
port, and enter bootloader. Verify the SHA before any write:

```sh
(cd backups && shasum -a 256 -c ebusd-adapter-stick-c6-original-2026-12-14.bin.sha256)
esptool --chip esp32c6 --port /dev/cu.usbmodem101 write-flash --flash-mode keep --flash-freq keep --flash-size keep 0x0 backups/ebusd-adapter-stick-c6-original-2026-12-14.bin
esptool --chip esp32c6 --port /dev/cu.usbmodem101 verify-flash 0x0 backups/ebusd-adapter-stick-c6-original-2026-12-14.bin
```

Substitute the actual port and backup path. Do not erase flash first or change
eFuses/encryption settings. The complete dump contains bootloader, partitions and
saved configuration. Confirm the original application boots and its settings are
correct before reconnecting eBUS. This restoration procedure has not been tried
on the validated unit.

## Private artifacts

`secrets.yaml`, backups/, `.esphome/`, captures/raw/ and captures/tmp/ are ignored.
Firmware binaries contain credentials. Configuration/build logs and resolved
private diagnostics must remain local. Docker mounts only the explicit paths in
compose.yaml, never backups/ or the entire repository. The public excerpt and
anonymization rules are in [capture provenance](../research/captures/README.md).
