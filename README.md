# ESPHome BridgeNet gateway

A local ESPHome gateway for BridgeNet over eBUS, developed to replace an existing
ebusd integration for the **Chaffoteaux Aquanext Split Inverter 270 L**.
The current **0.1.0** provides passive capture, generic register decoding and
normal acquisition of the configured Aquanext profile, plus explicitly authorized,
bounded research sessions through the encrypted ESPHome API. The permanent research
core works without a device profile: unknown register reads and raw transactions
are available without further OTA, under separate runtime read/write authorization.
The shipped packages add the Aquanext profile without changing the pinned transport.
The stage 5 cache, individual acquisition and a two-register grouped read have
short hardware validation. Startup cadence and broader groups remain qualified
in the research record. Normal/reduced setpoint, antibacterial enablement/temperature,
power, Preheat, schedule-mode and Green/Comfort/Fast writes have bounded hardware validation.
[Advanced API and automatic clock writes](research/hardware-validation.md#api-and-automatic-clock-confirmation-16-december-2026)
returned firmware `confirmed`, with matching broadcasts and owner IHM verification.
Holiday activation/stop was verified on the IHM; return dates from gateway and
IHM programming have bus/API evidence and owner confirmation in HA.
Boost ON/OFF has owner HA validation and IHM evidence of transient ON followed by
automatic OFF, including after manual activation. Firmware confirmation of Boost
ON and holiday commands remains unqualified. Write authorization windows start
closed; real writes still require explicit owner approval.
Native Aquanext controls and read-only installer diagnostics are exposed on a
sub-device via the gateway, including Silent, tank volume, holiday date/time and
optional clock synchronization. See the [entity reference](docs/entities.md) for
installer restrictions, pending HA/IHM checks and the unresolved no-fault code.
Research write windows remain closed until explicitly authorized.
No ebusd, MQTT, cloud or Nestor service is required at runtime.

## Verified compatibility and hardware

Validation covers one Aquanext installation with an **ebusd Adapter v5 C6 Stick**
(ESP32-C6FH4 revision 0.2, 4 MiB flash): passive reception, synchronous `2000`,
deferred `2001`/`200e`, encrypted OTA and generic decoding. Other BridgeNet devices
and adapter revisions are unverified. Historical Nimbus replay is protocol
evidence, not a claim of hardware support. See [hardware evidence](research/hardware-validation.md).

You need the Stick, access to the equipment's eBUS connection, a USB data cable
for initial installation/recovery, Wi-Fi/LAN access, and a Mac with Colima,
Docker Compose, uv and native esptool. The qualified ebusd functions are exposed with the installer read-only policy;
HA validation of the new controls remains to be completed.

## Installation and use

Follow [installation and recovery](docs/installation.md) before connecting new
hardware. Initial USB installation is performed off bus; ordinary updates use
encrypted OTA. Build and deployment remain separate actions.

The standard gateway starts its configured reads automatically. Start with the
[configuration guide](docs/configuration.md) and [capture/replay usage](docs/usage.md).
Research reads require explicit authorization and bounded sessions; acquisition
can be paused and resumed without OTA. Component defaults remain passive.

## Documentation and development

- [Read-only entities](docs/entities.md): Aquanext data and gateway diagnostics.
- [Documentation](docs/README.md): current operation, architecture and development.
- [Research](research/README.md#validated-functions-and-experimental-findings):
  validated functions, experimental findings, raw observations and external leads.
  Native energy, schedule readout and history are research candidates, not shipped features.
- [Original reference](reference/README.md): ebusd and Home Assistant contract.
- [Remaining work](TODO.md) and [version history](CHANGELOG.md).
- [GPL v3](LICENSE) and [third-party provenance](THIRD_PARTY_NOTICES.md).
