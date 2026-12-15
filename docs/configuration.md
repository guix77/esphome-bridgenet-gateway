# Configuration

`gateway.yaml` is the authoritative device configuration; compose.yaml and uv.lock
pin the container and host dependencies. Do not substitute floating versions.
The upstream eBUS SHA and framework/platform versions are specified in gateway.yaml.

## Identity, encryption and network

Keep these installation defaults:

```yaml
name: bridgenet-gateway
name_add_mac_suffix: true
friendly_name: BridgeNet Gateway
```

ESPHome appends a per-device MAC suffix to the effective hostname and friendly
name. With suffixing enabled, ESPHome limits the base name to 24 characters.
Wi-Fi credentials and the API key come from the three keys in
secrets.yaml.example. `ota.encryption:` inherits the API key and requires encrypted
OTA; no password is configured. The API works without Home Assistant. Wi-Fi and
API reboot timeouts are disabled; Wi-Fi power saving is disabled.

## Bus and read policy

The validated Stick uses RX GPIO14, TX GPIO15, both inverted, UART 2400 8N1.
The board definition `esp32-c6-devkitm-1` is a build profile, not the adapter's
physical model. Do not copy Shield Ethernet pin assignments onto a Stick.
The eBUS initiator is `31`, with a configured arbitration delay of 200 microseconds.
Observed foreign traffic using our source address inhibits active sessions.

`listen_only: true` and `allow_active_reads: false` keep boot passive. There is no
automatic polling. Every new real read requires explicit authorization and a
temporary configuration/OTA change; restore the lock after the experiment.

The firmware policy in `components/bridgenet/research_core.h` admits only existing
Aquanext reference tuples: `2000` to `7c` or `2001` to `fe`. It does not expose a
write or arbitrary-hex endpoint. Sessions last 1–300 seconds, with one request in
flight, at least five seconds between admissions and a ten-second result window.
The upstream rate limit is also configured at 0.2 transactions/second. No scan
`203a`/`203b` or reset `2034` may be sent.

## Instrumentation

UART debug observes both directions without becoming a second UART consumer
(`dummy_receiver: false`). It groups up to 32 bytes or 20 ms; RX buffering is
1,024 bytes. These are software block timestamps, not bit-level electrical
measurements. Logs use INFO globally, WARN for the upstream eBUS component and
a 1,024-byte logger TX buffer. For the exported schema see
[architecture](architecture.md); for counters and CLI behavior see [usage](usage.md).
