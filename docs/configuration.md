# Configuration

`bridgenet-gateway.yaml` is the tracked local Standard configuration. It includes
`packages/aquanext/base.yaml`, uses checkout-backed components and supplies the
three existing secrets. Compose and uv.lock pin the container and host tools.
The upstream transport SHA and framework/platform pins remain in `packages/base.yaml`.

## Packages and optional profiles

| Package | Responsibility |
|---|---|
| `packages/base.yaml` | Reference Stick C6, pinned transport, generic core, diagnostics and encrypted API/OTA; no device polls or research actions. |
| `packages/aquanext/base.yaml` | Includes the common base; declares the Aquanext sub-device, Standard observations, controls and normal acquisition. |
| `packages/developer.yaml` | Explicit opt-in generic research API and UART capture; no device profile required. |
| `packages/aquanext/developer.yaml` | Includes generic Developer and adds Aquanext research commands. Add alongside the Aquanext base. |
| `packages/distribution.yaml` | Shared Web provisioning, adoption and stock update policy; no device functionality or Developer API. |
| `packages/aquanext/distribution.yaml` | Assembles Aquanext Standard and the common distribution package. |
| `firmware/aquanext.yaml` | Versioned public Standard reference and Device Builder import metadata. |

Local development, remote packages and Web firmware share the same functional
base packages. Standard exposes normal HA controls but no `research_*` actions.
Developer is an explicit package addition, independently of local or remote source
selection. Developer enables by default every hidden Standard entity through
metadata-only overrides, sharing its existing definitions and polls. Both research
authorization windows still start closed.

For installation, use the [complete package configuration](installation.md#esphome-packages-installation).
The [Developer guide](developer.md) covers optional research tools, profile-free
composition and periodic Developer measurements. Local source selection is in
[development](development.md#local-checkout).

## Remote packages and Web installer

Standard and Developer package references use `v0.1.1`. Keep every
project package and any `component_source` override on that same reference.
The [installation guide](installation.md) is the user entry point; no checkout or
Web provisioning is required for a personal ESPHome package configuration.

The Web installer distributes Standard Aquanext only. `packages/distribution.yaml`, its Aquanext
assembly and `firmware/aquanext.yaml` define that separate distribution path;
they are not needed for package installation. The existing configuration is described in [development](development.md#distribution-packages).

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

Customize the network base name through `substitutions.device_name`; keep the
MAC suffix policy unless you intentionally manage distinct per-unit identities.
For new or overridden equipment entities, retain `device_id: aquanext_device`;
gateway diagnostics belong to the main device. HA enablement defaults are initial
registry defaults rather than overrides of a user's existing registry choices.

## Customization

Home Assistant is the supported integration. A personal
[package configuration](installation.md#esphome-packages-installation) can extend
the firmware with other ESPHome components. Alternative integrations, including
REST or MQTT, are user-maintained customizations outside the project's support
scope; neither is enabled in the supplied firmware. A setup without Home Assistant
also needs an alternative ESPHome time source and timezone for clock-dependent
functions.

## Bus and read policy

The validated Stick uses RX GPIO14, TX GPIO15, both inverted, UART 2400 8N1.
The board definition `esp32-c6-devkitm-1` is a build profile, not the adapter's
physical model. Do not copy Shield Ethernet pin assignments onto a Stick.
The eBUS initiator is `31`, with a configured arbitration delay of 200 microseconds.
Observed foreign traffic using our source address inhibits active sessions.

## Acquisition and authorization

Component defaults are passive: `allow_active_reads: false`,
`continuous_acquisition: false`, `allow_writes: false`, with an empty poll list.
The Standard Aquanext package explicitly enables all three capabilities and declares
its existing standard acquisition profile. Normal reads start automatically after
component setup; neither research nor write authorization is armed at boot.
The transport initializes with `listen_only: true`; BridgeNet enables acquisition
only after validating its configuration.

`continuous_acquisition` requires `allow_active_reads`. `allow_writes` permits
opening a write window; it never sends a parameter write by itself. Explicit
research writes require owner authorization, a bounded research read session and
a separate bounded write session. Native HA controls use the existing typed command
validation and read-back path; they do not arm research sessions. Installing or
removing Developer, or changing capabilities, requires a build/OTA. Opening or
closing sessions in Developer does not. No API connection is needed to keep normal
reads running, and no timer silently renews research authorization.

Pause/resume, bounded research sessions and raw transaction authorization are
Developer-only interfaces; see [session lifecycle](developer.md#authorization-and-session-lifecycle).
The normal Aquanext allowlist applies to periodic profile reads and typed
commands, not generic research. No automatic discovery or reset is initiated.

A poll accepts either `register` for a single ID or `registers` for exactly two
IDs with command `2000`. IDs may not overlap another poll at the same destination
and command. Explicit pairs are always sent together even with `group_reads: false`.
The fixed limit is 96 configured polls and 128 cached register keys.

This component-schema excerpt is for a profile-free composition, not an overlay
on the Aquanext poll list (ESPHome merges lists):

```yaml
bridgenet:
  id: research
  ebus_id: ebus_hub
  allow_active_reads: false
  continuous_acquisition: false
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
ceiling. A startup warning
identifies polling intervals whose theoretical demand exceeds the request budget;
actual scheduling also depends on responses, priorities and fresh observations.

Queue, transport and explicit-request deadlines are described in the
[Developer reference](developer.md#authorization-and-session-lifecycle).

`prefer_broadcast` suppresses a periodic poll while a valid observation remains
within `max_age`, including a response to another master's read. The check is
repeated for queued polls before grouping and dispatch. Without this preference, intervals
are attempted regardless of cache freshness. No universal broadcast period is
assumed. Freshness of limits is independent of value freshness.

`group_reads` is false by default. When enabled, it combines compatible periodic `2000` reads only, up to eight IDs; it never batches
writes or `2001` requests. A grouped failure disables grouping for that boot and
returns those polls to individual scheduling without an immediate retry burst.

User command ranges, fresh device-limit checks, holiday preparation and
confirmation behavior are documented in [entities](entities.md#business-entities-aquanext).
Per-path technical validation is kept in the
[hardware record](../research/topics/aquanext/README.md#qualification-summary).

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

The [entity catalogue](entities.md#clock-diagnostics-and-synchronization) describes
Device clock, Clock out of sync and Sync clock, including freshness, tolerance,
retained-state behavior and automatic correction. Explicit Developer clock and
holiday commands use device-local calendar fields rather than an inferred host
timezone or automatic host-clock write.

## Instrumentation

UART capture is an explicit Developer addition; see
[instrumentation](developer.md#uart-instrumentation) and the
[capture contract](architecture.md#capture-contract).

## Startup reads

`bridgenet.startup_reads` is a list of up to 16 synchronous, initial read requests.
Entries specify `destination`, `command` and a quoted hexadecimal `payload` of
1–32 bytes. The device profile must explicitly approve the exact request syntax;
without a profile, or for an unapproved request, setup fails passively. This does
not widen generic research permissions for command `2002`.

The Aquanext base includes the main-board identity request:

```yaml
startup_reads:
  - destination: 0x7c
    command: 0x2002
    payload: "000000"
```

This is already included; do not append it again. Startup requests use the same
bounded scheduler, transaction spacing and transport as normal polls, with no
second queue. They are admitted only with normal acquisition enabled, once per
boot, not on HA connection. Unsent work paused by `session 0` can resume; attempted
or expired requests are not automatically repeated. Distinct commands remain
separate bus transactions.
Standard and Developer inherit the same list.

## Standard acquisition intervals

The Standard energy counters add three explicit uint32 pair reads every five
minutes with passive preference. This adds at most 36 scheduled requests per hour
without changing the original acquisition intervals or five-second transaction
spacing. A passive pair suppresses its poll only when both words are valid and
fresh in the same observation.

The shipped YAML defines temperature reads every 60 seconds (tank/dome and
refrigerant circuit), user parameters every five minutes when no sufficiently
fresh passive observation exists, and installer parameters (including P6/P12) on acquisition startup
then hourly. Heating state and current target temperature remain passive-only.
"Startup" means acquisition after boot, or the first bounded session in a
bounded-only configuration. Pause/resume retains existing poll deadlines and does
not restart hourly reads. Both authorization sessions still start closed. Confirmation reads are queued
as soon as possible within the common configurable transaction spacing.

The application queue deadline is 180 seconds in the common base package to
accommodate initial acquisition of the full profile at the provisional five-second spacing.
Intervals are targets, not simultaneous sampling guarantees; actual attempts can
be delayed by outstanding transactions and explicit requests.

These are YAML settings, not firmware presets or dynamic API configuration.
Cache `max_age` expresses whether an observation is usable internally, independently
of poll frequency. HA retains the last valid published value regardless of age. UART
and research records are never downsampled to match a future HA update interval.

## Entities

`bridgenet.entities` declares gateway diagnostics; `bridgenet_aquanext.entities`
declares equipment observations and the native Holiday end preparation input.
Program holidays and Stop holidays are explicit template buttons. Standard
ESPHome template switches, numbers and selects in `packages/aquanext/base.yaml` reuse
the profile cache and typed commands. They do not poll the bus independently.
Entity metadata and control policy are described in [entities](entities.md).
Silent uses a five-minute poll and TANKVOL an hourly poll. The profile enables
normal read/write capability independently of Developer; capability alone never
opens research authorization.


### Initial acquisition order

Active reads are admitted in this order at startup:

1. Power, Heating mode, Boost, Schedule mode and temperature setpoints.
2. Tank and outdoor temperatures.
3. Total energy and the two energy subcounters.
4. Preheat, Silent, Antibacterial and Antibacterial interval.
5. One-time main-board identity and Error history reads.
6. Refrigerant temperatures and other installer diagnostics.
7. Developer experimental measurements, including unknown registers.

Technical diagnostics and Developer experimental polls set `after_startup: true`
and wait until the one-time startup attempts have completed or failed. Once that
wait ends, Standard diagnostics precede Developer experiments in the shared poll
list. Equal-time jobs retain their admission order. Fresh passive observations
can satisfy a poll without a request.

Passive-only entities, including Weekly schedule, are processed as announcements
arrive; they do not wait in this read queue. Weekly schedule requires all 14
blocks before its first publication. Configured intervals and transaction spacing
still apply; this ordering does not guarantee a fixed startup delay or recover a
stopped transport. Explicit research requests retain their existing scheduling.
