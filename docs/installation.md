# Installation, updates and recovery

## Prerequisites

The validated setup is identified in the [hardware record](../research/hardware-validation.md).
Use a USB data cable, macOS-native esptool 5.7.0 for initial installation/recovery,
Docker Compose with local Colima, and uv for host tools. Do not run the historical
Compose file under reference/. No ESPHome Dashboard or add-on is needed.

Copy `secrets.yaml.example` to ignored `secrets.yaml` and provide `wifi_ssid`,
`wifi_password` and `api_encryption_key`. Preserve existing credentials on an
installed device. API and OTA use the same key; no extra OTA password is needed.
See [configuration](configuration.md) before editing bridgenet-gateway.yaml.

## First installation

For off-bus commissioning, build with `continuous_acquisition: false`,
`allow_active_reads: false` and `allow_writes: false`. The shipped bridgenet-gateway.yaml
explicitly enables normal operation for the already validated installation;
its automatic reads are not the off-bus commissioning configuration. Enable the
normal profile by an authorized OTA only after the passive checks below.

Keep the eBUS disconnected. Preserve an original full-flash backup and its SHA-256
file in ignored backups/ before replacing an adapter's firmware. Never overwrite
that backup. Do not copy another device's firmware or credentials.

Run the build/verification workflow in [development](development.md) first.
Use the factory image identified by the private verification manifest. Confirm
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

Use Docker CLI OTA after a necessary build and successful verification:

```sh
python3 tools/dev.py ota --host 192.0.2.10
python3 tools/dev.py logs --host 192.0.2.10
```

Replace the documentation IP with the device's explicit LAN IP. The current local
address and identity are stored privately in `.esphome/device.json`; resolve again
if DHCP changes. API uses TCP 6053 and OTA TCP 3232. Do not depend on mDNS through
the container VM or change the global Docker context. USB is for recovery after
initial installation. Never use `esphome run` or combine compile and upload.
Verify encrypted API identity and acquisition diagnostics after updating: normal
reads should run when configured, with research and write windows closed. In Developer, routine
session opening/closure and pause/resume do not require an OTA. Standard does not
expose those research actions.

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
compose.yaml (including packages/), never backups/ or the entire repository. Public excerpts belong in
[research/captures](../research/captures/README.md), with provenance and review.
