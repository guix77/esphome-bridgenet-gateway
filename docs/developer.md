# Developer extension and research tools

Standard exposes no research API or UART capture observer. Add Developer explicitly
when you need capture, unknown-register reads, raw transactions or typed research
writes. This is independent of whether the firmware uses local or remote sources.
Offline replay and diff work without a connected gateway or Developer firmware.

## Install the extension

Add this alongside the existing Standard package in your personal ESPHome YAML:

```yaml
packages:
  developer: github://guix77/esphome-bridgenet-gateway/packages/aquanext/developer.yaml@v0.1.4
```

Keep the Standard package and `component_source` on the same release as this
extension; see [package installation](installation.md#esphome-packages-installation).
Validate, compile and install your personalized configuration to add or remove
Developer. The Web installer offers Standard only; add Developer through packages.

In a local checkout, put this in ignored `bridgenet-gateway.local.yaml`:

```yaml
packages:
  device: !include bridgenet-gateway.yaml
  developer: !include packages/aquanext/developer.yaml
```

The tracked root already selects local components. Use the same `--config-file`
selection for config, build, verification, logs and authorized OTA, as described in
[development](development.md#local-checkout).

## Entity enablement defaults

Every entity disabled by default in Standard is enabled by default when the
matching Developer package is added. This includes the refrigerant temperatures,
installer diagnostics (including P6/P12), Device clock, Error history and the two
energy subcounters. Main board firmware version is already enabled by default in Standard. Names, device assignment, units, state classes, read-only status and
acquisition settings are inherited unchanged from Standard.

The Developer overlay changes only `disabled_by_default` for these entities; it
neither redeclares them nor duplicates their polls. A personal YAML can override
that default again. Existing HA registry choices may still require manual entity
enablement. Enabling an entity does not turn on its control or arm a research/write
session; in particular Sync clock retains its existing switch state and policy.

## Profile-free research and periodic measurements

For research without an equipment profile, compose `packages/base.yaml` and
`packages/developer.yaml` instead, with network credentials and an API key. The
common base supplies the reference Stick hardware and generic core; it declares
no device polls. Raw transactions and unknown-register reads do not need an
Aquanext profile or per-register temporary firmware.

Device-specific Developer packages may also add their own periodic acquisitions
and HA entities for history. Use the common reader/cache/scheduler, qualified
profile rules, bounded capacity and sensible intervals. These normal periodic
jobs are separate from explicit session-bound research requests. Standard keeps
its own acquisition list, passive preference and spacing. The Aquanext Developer
package ships the experimental measurements below.

### Experimental Aquanext measurements

All 29 diagnostic sensors are enabled by default and belong to the Aquanext
sub-device. Their declarations, acquisitions and additional read-register list live
only in `packages/aquanext/developer.yaml`; Standard and Web do not include them.

| Sensors | Published representation | Acquisition |
|---|---|---|
| `unknown_60a0`, `unknown_61a0`, `unknown_68a0`, `unknown_6ba0`, `unknown_6d13`, `unknown_6f9e`, `unknown_709e`, `unknown_70a0`, `unknown_71a0`, `unknown_72a0`, `unknown_73a0` | Signed 16-bit LE / 10 °C | 15 minutes |
| Ariston NET temperature (`63a0`) | Signed 16-bit LE / 10 °C | 15 minutes |
| `unknown_49ac`, `unknown_4aac`, `unknown_42ae`, `unknown_49ae`, `unknown_62a0` | Raw unsigned 16-bit LE values | 1 hour |
| `unknown_d140` | Raw unsigned byte | 1 hour |
| `unknown_40af`, `unknown_41af`, `unknown_42af`, `unknown_44af` | Raw unsigned 16-bit LE values | 1 hour |
| Heat pump operating hours (`44d8/45d8`) | Unsigned 32-bit hours: low word first, each word LE | 1 hour |
| Powered-on hours (`56d8/57d8`) | Unsigned 32-bit hours: low word first, each word LE | 1 hour |
| `unknown_46d8_47d8`, `unknown_4cd8_4dd8`, `unknown_4ed8_4fd8`, `unknown_52d8_53d8`, `unknown_54d8_55d8` | Unsigned 32-bit values: low word first, each word LE | 1 hour |

Register meanings, hypotheses and device observations are maintained in
[measurement research](../research/topics/aquanext/measurements.md).
The two operating-hour sensors publish `h` with the duration device class; their
internal YAML IDs remain `unknown_44d8_45d8` and `unknown_56d8_57d8`. Raw state
and unidentified AF/D8 sensors have no unit or device class. These diagnostics,
including the operating-hour and temperature sensors, have no statistics state
class. ESPHome sensors use floating point, so large uint32 values may be rounded;
the generic cache retains
the exact raw words.

Experimental polls use `after_startup: true` so they wait for main-board identity
and Error history acquisition to finish before entering the normal read queue.
Passive observations remain usable during that wait.

Polls use `2000` to `7c`, prefer fresh passive observations, add no retry and retain
the common five-second transaction spacing. Nominal combined demand is below
the existing 0.2-request/second budget; bus contention may still delay samples.
D8 words are acquired together and
published only with the same nonzero observation identifier. Sensors sample the
cache every minute; missing, unavailable, wrong-width or older-than-two-interval
values skip publication, preserving any last valid state and emitting no sensor
publication log. Before the first valid reading the entity remains unknown. Temperature `8000` is treated as unavailable. Zero remains
a valid candidate value. Sampling the cache sends no bus request. Initial reads share the scheduler with
Standard polls and startup diagnostics, so experimental entities can populate
progressively over several minutes; eligibility at boot does not mean immediate
acquisition, and no fixed completion time is guaranteed.

The profile's optional `extra_read_registers` list adds only `2000`/`7c` reads to
the existing allowlist. It defaults to empty. It does not extend register identity,
source acceptance, validation, startup requests or write permissions. Existing
Standard acquisitions and enablement-only Developer overrides are preserved.
Normal Developer polls follow `session 0`/`resume`; they do not arm either research
session. This implementation has automated validation only, with no new hardware
compatibility or acquisition observation.

## Authorization and session lifecycle

Research reads require explicit owner approval for a bounded session; real writes
additionally require approval for the operation and a separate bounded write
session. Capability is not authorization. Never send discovery scans `203a`/`203b`
or reset `2034` during routine checks. Observing them is allowed. A caller's
read-only description does not establish that a raw payload is non-modifying.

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

The allowlist in `components/bridgenet_aquanext/aquanext.h` plus the explicit
Developer-only `extra_read_registers` list applies to normal Aquanext polls. Typed device commands retain their profile bounds and
explicit owner approval. Generic session reads accept unknown register IDs and
valid destination addresses using `2000`/`2001`; they bypass this profile policy.
Other request formats use the [raw transaction API](#generic-research-transactions).
Only well-formed `2000` lists of 1–8 IDs and single-ID `2001` payloads are currently
established as non-modifying raw requests. Every other raw command or payload
requires the separate write window, even if the caller describes it as a read.
No automatic address/register scan or reset is initiated.

Read and write sessions each last 1–300 seconds. One transport transaction is
admitted at a time. `queue_timeout` bounds application waiting, while
`transport_timeout` bounds an admitted explicit transport operation. For research
reads, the smaller of transport and per-register response timeouts bounds that pending operation;
for deferred `200e`, the response window starts after send completion. Too short a
transport deadline can require reboot because the upstream queue cannot cancel.
Standalone reads inherit a matching poll's timeout/retry settings, or default to
10 seconds/no application retry. Read backoff is bounded by the queue deadline.
Normal periodic reads follow the
[drain policy](architecture.md#acquisition-and-typed-commands).


## Host tools

A checkout is needed for the bundled host CLI and replay tools, even when the
installed firmware uses remote packages. This does not require switching its
component source to local.

Run commands from the repository root with `uv run --locked`. Replace
`192.0.2.10` with the explicit device LAN IP. The CLI uses the encrypted API and
`secrets.yaml`; never place secret values in command arguments. No API connection
is required to keep normal acquisition running.

## Passive capture and offline analysis

```sh
uv run --locked bridgenet --host 192.0.2.10 stats
uv run --locked bridgenet --host 192.0.2.10 cache --max-age-ms 60000
uv run --locked bridgenet --host 192.0.2.10 capture --seconds 45 --output captures/raw/session.jsonl
uv run --locked bridgenet replay captures/raw/session.jsonl
uv run --locked bridgenet diff captures/raw/before.jsonl captures/raw/after.jsonl
uv run --locked python tools/validate_replay.py captures/raw/session.jsonl
```

Capture output is created exclusively and never overwritten. `replay` reports
framing statuses, raw telegrams and register summaries, including unknown raw
values and aggregate payload errors. Its host-side Aquanext profile interprets only
explicit device/command/ID keys from the local reference. HA entities are described separately in [entities](entities.md).
`diff.same_registers` ignores frame order/grouping but still compares counts,
commands, values, flags and availability. `validate_replay.py` compiles a small
host C++ helper to compare the production decoder with Python; on new captures
it also checks embedded results. It accepts JSONL, ebusd raw logs or plain wire
fixtures and prints aggregate counts/hashes, not raw records.

## Normal acquisition and authorized research reads

With the Aquanext base included, normal acquisition runs independently of the
research session lifecycle. Observe it with `stats`, `cache` or `capture`. `stats` includes
`normal_acquisition`, `read_session` and `write_session` so normal activity and
temporary authorization can be distinguished.

To use the [pause/resume lifecycle](#authorization-and-session-lifecycle):

```sh
uv run --locked bridgenet --host 192.0.2.10 session 0
uv run --locked bridgenet --host 192.0.2.10 stats
uv run --locked bridgenet --host 192.0.2.10 resume
```

Wait for `passive: true` and `busy: false` before starting a strictly passive
capture. A normal in-flight poll drains on pause; an explicit-transaction transport
deadline or address conflict still inhibits rearming. Resume never opens a research or write window.
For an isolated read experiment, pause first, then open a bounded session and
resume normal acquisition after closing it. No interval or register-list
reconfiguration is involved.

Research reads require explicit owner authorization and the capability policy in
[configuration](configuration.md). These examples do not grant authorization:

```sh
uv run --locked bridgenet --host 192.0.2.10 session 60
uv run --locked bridgenet --host 192.0.2.10 read --destination 7c --command 2000 6313 --output captures/raw/read-6313.jsonl
uv run --locked bridgenet --host 192.0.2.10 read --destination fe --command 2001 6126 --output captures/raw/read-6126.jsonl
uv run --locked bridgenet --host 192.0.2.10 session 0
uv run --locked bridgenet --host 192.0.2.10 resume
```

The CLI never silently arms a session. `scan` is a list of at most 20 explicit
allowed registers, not address discovery. The CLI waits for a terminal firmware result, with a
configurable `--timeout` (default 45 seconds for reads), so budget the session for
queue and response time. Admission rejection, transport failure or missing result
makes the command fail. A broadcast's `broadcast_sent` means transmission only;
`broadcast_candidate` records structurally valid answers from the configured
owner. All candidates in the window remain visible; absence of a candidate is not a successful read.

A normal `read` bypasses cached values but can share a matching in-flight read.
Add `--max-age-ms 60000` to accept a sufficiently fresh cached observation instead.
The passive `cache` command does not require arming. Its incremental export ends
with `cache_result: completed`; the CLI waits for that marker within its result
deadline. Its records include value
and limit timestamps, state/provenance and the last read failure.

## Typed writes

Typed research writes require explicit owner approval for the specific operation,
an armed read session and a separate bounded write session. Installing Developer
only enables the capability; both sessions start closed and never rearm themselves.
The CLI opens neither session implicitly. Once Developer is installed, opening or
closing a session requires no temporary firmware or restoration OTA.

Advanced holiday writes require an explicit flag because its interpretation is
not fully established. The normal Program holidays button uses flag `0`.

For per-path adoption, confirmation and limitations, see the
[hardware qualification summary](../research/topics/aquanext/README.md#qualification-summary).
Native HA commands and holiday preparation are documented in
[entities](entities.md#control-exposure-policy) and [daily use](usage.md#holidays).

- `write REGISTER VALUE --output PATH`: a documented setting ID, with temperature
  values in integer tenths of a degree (for example 550 means 55.0 °C).
- `clock YYYY-MM-DDTHH:MM --output PATH`: explicit device-local fields, without
  timezone offset or seconds. It never writes the host clock automatically.
- `holidays --until YYYY-MM-DDTHH:MM --flag N --output PATH`: explicit end fields
  and reference flag; or `holidays --stop --output PATH` for the documented stop.
- `write-session SECONDS`: explicit 0–300 second write authorization, with zero
  disabling it. It requires an already armed research read session and configured
  capabilities. Closing this window leaves normal reads running. `session 0` also
  pauses normal reads; use `resume` afterward when appropriate.

Successful transport sending is logged as `sent`, not `confirmed`. Supported
settings schedule a verification read; fresh matching observations can confirm
the reported value. Write outcomes such as `unconfirmed`, expired authorization,
transport failure or an API disconnect must not trigger an automatic resend.
The CLI waits up to `--timeout` (405 seconds for holidays, 75 seconds for other writes) and reports anything
except confirmed as unsuccessful/uncertain. Clock writes are confirmed by matching
independent post-send device broadcasts; transport success alone is not adoption.

Holiday commands have a separate 360-second confirmation window after `sent`;
other commands retain `write_confirmation_timeout`. The holiday wait does not
occupy the transport/write slot or block other commands. Only CRC-valid CET
`77` → `fe` broadcasts qualify: active dates must match all seven bytes; a stop
accepts exactly `00 00 00 00 00 00 00` or `00 ff ff ff ff ff ff`.
Advanced research sessions retain their 300-second maximum; the CLI deadline
does not extend authorization. Closing or expiring either session can end advanced
confirmation early, without claiming
that the device rejected the write; native HA confirmation remains independent
of research windows. `session 0` cancels unsent commands and stops confirmation.

If a newer holiday command is sent after the shared slot becomes free, the older
observation wait ends `unconfirmed_superseded`; a late reply for the older date
cannot confirm the newer command. Neither this status nor a 360-second
`unconfirmed` establishes non-adoption. Native result logs include command and
payload; admission rejections also include a reason in `detail`.

The command IDs, destinations and value constraints are owned by the original
[reference](../reference/README.md) and the typed profile, not by CLI arguments.
`200e` writes contain a single value; they are not forged three-value read replies.
No register discovery or installation-parameter writes have been added.

## Generic research transactions

These capabilities remain available in Developer without an Aquanext or other
device profile. `read` accepts unknown IDs at a valid destination using its existing
`2000`/`2001` layouts. Its response is exported raw even when structural decoding
is unsupported; successful transport does not validate the candidate's meaning.
The standard acquisition allowlist is unchanged.

`transaction --destination HEX --command HEX --payload HEX --output PATH` sends
one request of up to 32 logical bytes through the existing scheduler. Omit CRC,
SYN and wire escaping; the transport provides them. All transactions require an
explicit bounded research session. Only established `2000` register lists (1–8
IDs) and single-ID `2001` requests can run without a write window. Every unknown
command or unestablished format requires an explicitly authorized write session;
there is no caller-provided read-only override. Opening a session is not owner
approval for arbitrary experiments. Routine scan/reset prohibitions still apply.

For a deferred reply, provide `--response-command HEX` and
`--response-timeout-ms 1..60000`; optionally narrow by `--response-source HEX`
and `--response-prefix HEX`. Source omission accepts any foreign source. Every
matching candidate is preserved, and window expiry returns `observed` or
`response_timeout`. Without these options, `completed` means transport success;
Synchronous response bytes appear as `transaction_result` status `response`.
Neither result proves setting adoption. Invalid selectors or oversized payloads
are rejected. Session/queue/transport deadlines and address-conflict protection
apply; ambiguous outcomes must not cause an automatic resend.

Once Developer is installed, no profile edits, recompilation or OTA are needed to
change these request fields.
Typed `write`, `clock`, `holidays` and the `clock-read` helper remain Aquanext-specific.

## Diagnostics and limits

`stats` exposes passive/busy/wedged state, upstream success/failure/arbitration/CRC
counters, frame/response/RX counts, peer count, queue losses and heap diagnostics.
Response counters distinguish passive observation from own active callbacks;
zero passive responses does not mean an active read had no answer.

- Cannot connect: check DHCP/IP and TCP 6053; check TCP 3232 separately for OTA.
  The container's `host.docker.internal` is not the device address.
- Session rejected: check configured capabilities, duration, current explicit request,
  address conflict or wedged state. Do not bypass these vetoes.
- Transport deadline or disable while queued: upstream cannot cancel its queue;
  rearming requires reboot. An already started handshake may finish. See the
  [protocol limitations](../research/protocol.md).
- Capture gaps, disconnects or reboot: pending bytes become fragments and replay
  synchronizes again at SYN. No reconnection silently retries reads or rearms.
- A callback without a complete raw counterpart can occur at capture boundaries;
  see the [hardware record](../research/gateway-validation.md#decoder-validation-stage-4).

Logs are an instrumented export, not proof of lossless physical capture. RX also
contains local TX echoes; replay uses RX only. Upstream DEBUG logs may help explain
NAK/timeouts during a dedicated investigation, but routine logs stay at the
configured levels. Do not publish complete captures or resolved configuration.

## Passive device clock observation

```sh
uv run --locked bridgenet --host 192.0.2.10 clock-read --seconds 45 --output captures/raw/clock.jsonl
```

This listens for `2070` from the Aquanext master using the original CSV's VTM +
HDA layout. It sends no API action or bus query and does not arm a session.
Full capture records are retained; decoded device-local clock observations are
printed separately. Invalid dates and extra bytes remain visible. No timezone is
inferred and no synchronization occurs. Absence of a broadcast is reported as
unobserved, not as permission to invent an active clock query.

## UART instrumentation

Developer enables UART debug; Standard does not install this observer. It observes
both directions without becoming a second UART consumer
(`dummy_receiver: false`). It groups up to 32 bytes or 20 ms; RX buffering is
1,024 bytes. These are software block timestamps, not bit-level electrical
measurements. Logs use INFO globally, WARN for the upstream eBUS component and
a 1,024-byte logger TX buffer. For the exported schema see
[architecture](architecture.md); for counters and CLI behavior see [diagnostics](#diagnostics-and-limits).

To disable raw UART capture in your ignored `bridgenet-gateway.local.yaml` while
keeping Developer entities and decoded-frame/result logs, add:

```yaml
uart:
  - id: !extend ebus_uart
    debug: !remove
```

Rebuild and deploy to apply this override. Raw UART records, including idle SYN
(`aa`) blocks, will no longer be exported. Restore UART debug and rebuild before
collecting raw captures for offline analysis; decoded logs alone do not replace
those bytes. Keep personal configuration files untracked.
