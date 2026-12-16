# Configuration

`gateway.yaml` is the authoritative device configuration; compose.yaml and uv.lock
pin the container and host dependencies. Do not substitute floating versions.
The upstream eBUS SHA and framework/platform versions are in
`packages/standard.yaml`, included by gateway.yaml.

## Packages and optional profiles

- `packages/standard.yaml`: board, transport, encrypted API/OTA, generic BridgeNet
  component and gateway diagnostics.
- `packages/developer.yaml`: permanent research API and read/write capabilities;
  both bounded authorization sessions still start closed.
- `packages/aquanext.yaml`: optional Aquanext profile, business entities, unchanged
  standard poll list and typed experimental commands.

The shipped gateway includes all three. Omit only the Aquanext package for generic
research without a device profile: capture, structured reads and raw transactions
remain available, with no background polls. The device profile is not needed to
open or enforce research/write sessions. Adding a new research register, destination,
command or payload requires no firmware change; raw-format interpretation can
remain on the host. Research authorization is runtime state, not a package switch.

## Identity, encryption and network

Keep these installation defaults:

```yaml
name: bridgenet-gateway
name_add_mac_suffix: true
friendly_name: BridgeNet gateway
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

## Acquisition and authorization

Component defaults are passive: `allow_active_reads: false`,
`continuous_acquisition: false`, `allow_writes: false`, with an empty poll list.
The shipped gateway.yaml explicitly enables all three capabilities and declares
its existing standard acquisition profile. Normal reads start automatically after
component setup; neither research nor write authorization is armed at boot.
The transport initializes with `listen_only: true`; BridgeNet enables acquisition
only after validating its configuration.

`continuous_acquisition` requires `allow_active_reads`. `allow_writes` permits
opening a write window; it never sends a parameter write by itself. Each real
write still requires explicit owner authorization, a bounded research read session
and a separate bounded write session. Capability changes require a build/OTA;
opening or closing these sessions does not. No API connection is needed to keep
normal reads running, and no timer silently renews research authorization.

`session 0` closes both sessions and pauses normal acquisition. A pending normal
poll may drain before passive mode is reached; no further poll is admitted.
`resume` restores the configured normal profile without opening either session.
Pause is RAM-only: reboot restores configured normal acquisition, with both
authorization windows closed. Use `continuous_acquisition: false` for a firmware
that must remain passive after reboot.
While normal acquisition is paused, an authorized bounded research session admits
its explicit requests without starting the background poll list. Research-session
expiry preserves the prior normal/paused state. In legacy bounded-only
configuration, periodic reads still require an armed session.

The unchanged allowlist in `components/bridgenet_aquanext/aquanext.h` applies to
normal Aquanext polls. Typed device commands retain their profile bounds and
explicit owner approval. Generic session reads accept unknown register IDs and
valid destination addresses using `2000`/`2001`; they bypass this profile policy.
Other request formats use the [raw transaction API](usage.md#generic-research-transactions).
Only well-formed `2000` lists of 1–8 IDs and single-ID `2001` payloads are currently
established as non-modifying raw requests. Every other raw command or payload
requires the separate write window, even if the caller describes it as a read.
No automatic address/register scan or reset is initiated.

```yaml
bridgenet:
  id: research
  ebus_id: ebus_hub
  allow_active_reads: false
  allow_writes: false
  min_request_interval: 5s
  transport_timeout: 10s
  queue_timeout: 30s
  write_confirmation_timeout: 30s
  group_reads: false
  polls:
    - destination: 0x7c
      command: 0x2000
      register: 0x6313
      interval: never
      max_age: 60s
      response_timeout: 10s
      retries: 0
      prefer_broadcast: true
```

This example does not enable transmissions. Set an interval instead of `never`
only for an authorized experiment. Each poll can configure its own interval,
maximum observation age, response timeout, read retries (0–3) and freshness
preference. Time values are positive milliseconds through one hour. Disabling a
poll does not disable passive cache updates for that register.

The five-second `min_request_interval` default is provisional and configurable,
not an architectural lower bound. It also sets the upstream startup/steady rate
ceiling through the existing hub API; there is no second fixed five-second
ceiling. Hardware trials will determine an appropriate cadence. A startup warning
identifies polling intervals whose theoretical demand exceeds the request budget;
actual scheduling also depends on responses, priorities and fresh observations.

Read and write sessions each last 1–300 seconds. One transport transaction is
admitted at a time. `queue_timeout` bounds application waiting, while
`transport_timeout` bounds an admitted transport operation. For reads, the smaller
of transport and per-register response timeouts bounds that pending operation;
for deferred `200e`, the response window starts after send completion. Too short a
transport deadline can require reboot because the upstream queue cannot cancel.
Standalone reads inherit a matching poll's timeout/retry settings, or default to
10 seconds/no application retry. Read backoff is bounded by the queue deadline.

`prefer_broadcast` suppresses a periodic poll while a valid observation remains
within `max_age`, including a response to another master's read. The check is
repeated for queued polls before grouping and dispatch. Without this preference, intervals
are attempted regardless of cache freshness. No universal broadcast period is
assumed. Freshness of limits is independent of value freshness.

`group_reads` remains false by default: only the `6313`/`6413` pair has hardware
validation; broader groups are still experimental. It
combines compatible periodic `2000` reads only, up to eight IDs; it never batches
writes or `2001` requests. A grouped failure disables grouping for that boot and
returns those polls to individual scheduling without an immediate retry burst.

Temperature writes use tenths of a degree and the original profile bounds. Fresh
reported limits (within 60 seconds) further restrict these bounds. They never
silently expand them. Clock inputs are explicit device-local calendar fields;
no current timezone offset or automatic time synchronization is inferred.
Advanced holiday writes require an explicit flag because its interpretation is
not fully established. The native Program holidays button uses the existing flag
`0`; Holiday end only prepares its input locally. Normal/reduced setpoint,
antibacterial enablement/temperature, power, Preheat, schedule-mode and
Green/Comfort/Fast writes have hardware validation;
[Advanced API and automatic clock confirmation](../research/hardware-validation.md#api-and-automatic-clock-confirmation-16-december-2026)
have hardware validation. Holiday activation/stop has
[IHM validation](../research/hardware-validation.md#holiday-write-validation), and
return dates have [bus/API and HA validation](../research/hardware-validation.md#holiday-end-read-publication-15-december-2026).
Boost activation has [IHM and owner HA evidence](../research/hardware-validation.md#boost-write-trial),
including automatic return to OFF with the dome above the setpoint. Firmware
confirmation of Boost ON and holiday stop remains unqualified. Native HA holiday
activation has [confirmation evidence](../research/hardware-validation.md#native-ha-holiday-confirmation-16-december-2026). See the [hardware record](../research/hardware-validation.md#schedule-mode-write-validation).

## Timezone and calendar conversions

The Home Assistant time source `ha_time` omits `timezone` by default. Home Assistant
2026.3 or newer supplies its timezone and DST rules through the native ESPHome API;
subsequent updates replace these rules at runtime. To use a fixed YAML override,
add this to your top-level configuration:

```yaml
time:
  - id: !extend ha_time
    timezone: Europe/Paris
```

An explicit timezone disables the native Home Assistant timezone override. Clock
and holiday dates use ESPHome's native local-calendar conversions, including the
rules for the date being converted. Nonexistent or ambiguous DST times are rejected.
In dynamic mode, timestamp publication, holiday date validation and automatic clock
correction wait for timezone reception, including when Home Assistant uses UTC.
An older API client that supplies only the time cannot release this guard; use an
explicit YAML timezone in that case. No extra entity or authorization session is added.

`Sync clock` retains its existing restored state (default OFF), 60-second check,
fresh passive clock requirement (under 120 seconds), two-minute drift threshold
and five-minute interval between admitted correction attempts. Drift compares UTC
epoch seconds and accounts for time elapsed since the passive observation. The
guard only prevents corrections while the local timezone is unknown. Explicit
research clock/holiday commands still accept the device-local fields described above.

## Instrumentation

UART debug observes both directions without becoming a second UART consumer
(`dummy_receiver: false`). It groups up to 32 bytes or 20 ms; RX buffering is
1,024 bytes. These are software block timestamps, not bit-level electrical
measurements. Logs use INFO globally, WARN for the upstream eBUS component and
a 1,024-byte logger TX buffer. For the exported schema see
[architecture](architecture.md); for counters and CLI behavior see [usage](usage.md).

## Standard acquisition intervals

The shipped YAML defines temperature reads every 60 seconds (tank/dome and
refrigerant circuit), user parameters every five minutes when no sufficiently
fresh passive observation exists, and installer parameters on acquisition startup
then hourly. Heating state and current target temperature remain passive-only.
"Startup" means acquisition after boot, or the first bounded session in a
bounded-only configuration. Pause/resume retains existing poll deadlines and does
not restart hourly reads. Both authorization sessions still start closed. Confirmation reads are queued
as soon as possible within the common configurable transaction spacing.

The application queue deadline is 180 seconds in gateway.yaml to accommodate
initial acquisition of the full profile at the provisional five-second spacing.
Intervals are targets, not simultaneous sampling guarantees; actual attempts can
be delayed by outstanding transactions and explicit requests. Hourly/five-minute
configuration does not claim a hardware observation of a whole such cycle.

These are YAML settings, not firmware presets or dynamic API configuration.
Cache `max_age` expresses whether an observation is usable internally, independently
of poll frequency. HA retains the last valid published value regardless of age. UART
and research records are never downsampled to match a future HA update interval.

## Entities

`bridgenet.entities` declares gateway diagnostics; `bridgenet_aquanext.entities`
declares equipment observations and the native Holiday end preparation input.
Program holidays and Stop holidays are explicit template buttons. Standard
ESPHome template switches, numbers and selects in `packages/aquanext.yaml` reuse
the profile cache and typed commands. They do not poll the bus independently.
Entity metadata and control policy are described in [entities](entities.md).
The qualified Silent register adds a five-minute poll and TANKVOL an hourly poll;
all existing poll intervals, passive preference and transaction spacing remain
unchanged. The profile enables normal read/write capability independently of the
optional developer package; capability alone never opens research authorization.
