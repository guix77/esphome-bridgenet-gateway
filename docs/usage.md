# Usage and troubleshooting

Run commands from the repository root with locked host dependencies. Replace
`192.0.2.10` with the explicit device LAN IP. The CLI uses the encrypted API and
secrets.yaml; do not place secret values in command arguments.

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

## Authorized reads only

First follow the temporary enablement policy in [configuration](configuration.md).
The following examples do not grant authorization or enable firmware themselves:

```sh
uv run --locked bridgenet --host 192.0.2.10 session 60
uv run --locked bridgenet --host 192.0.2.10 read --destination 7c --command 2000 6313 --output captures/raw/read-6313.jsonl
uv run --locked bridgenet --host 192.0.2.10 read --destination fe --command 2001 6126 --output captures/raw/read-6126.jsonl
uv run --locked bridgenet --host 192.0.2.10 session 0
```

A session enables acquisition for its bounded duration. With the default empty
poll list it sends no read by itself; configured periodic polls start while it is
armed. The CLI never silently arms a session. `scan` is a list of at most 20 explicit allowed registers,
not address discovery. The CLI waits for a terminal firmware result, with a
configurable `--timeout` (default 45 seconds for reads), so budget the session for
queue and response time. Admission rejection, transport failure or missing result
makes the command fail. A broadcast's `broadcast_sent` means transmission only;
`broadcast_candidate` records structurally valid answers from the configured
owner. All candidates in the window remain visible; absence of a candidate is not a successful read.

A normal `read` bypasses cached values but can share a matching in-flight read.
Add `--max-age-ms 60000` to accept a sufficiently fresh cached observation instead.
The passive `cache` command does not require arming. Its records include value
and limit timestamps, state/provenance and the last read failure. Periodic reads
are configured in YAML and run only while the bounded read session is armed.

## Typed writes

Normal/reduced setpoint unchanged/decrease/restore writes and schedule-mode
`Schedule` → `Always on` → `Schedule` have bounded hardware validation. Clock
correction has one validated trial; other families remain unverified. Do not run a real write without
explicit owner authorization for that operation.
The firmware must temporarily enable both reads and writes, followed by separate
read and write sessions. The CLI never opens either session implicitly. The API
and CLI expose no arbitrary-hex operation.

- `write REGISTER VALUE --output PATH`: a documented setting ID, with temperature
  values in integer tenths of a degree (for example 550 means 55.0 °C).
- `clock YYYY-MM-DDTHH:MM --output PATH`: explicit device-local fields, without
  timezone offset or seconds. It never writes the host clock automatically.
- `holidays --until YYYY-MM-DDTHH:MM --flag N --output PATH`: explicit end fields
  and reference flag; or `holidays --stop --output PATH` for the documented stop.
- `write-session SECONDS`: explicit 0–300 second write authorization, with zero
  disabling it. It also requires an already armed read session and firmware locks.

Successful transport sending is logged as `sent`, not `confirmed`. Supported
settings schedule a verification read; fresh matching observations can confirm
the reported value. Write outcomes such as `unconfirmed`, expired authorization,
transport failure or an API disconnect must not trigger an automatic resend.
The CLI waits up to `--timeout` (75 seconds by default) and reports anything
except confirmed as unsuccessful/uncertain. Clock and holiday operations currently
lack reliable confirmation and therefore remain unconfirmed after sending.

The command IDs, destinations and value constraints are owned by the original
[reference](../reference/README.md) and the typed profile, not by CLI arguments.
`200e` writes contain a single value; they are not forged three-value read replies.
No register discovery or installation-parameter writes have been added.

## Diagnostics and limits

`stats` exposes passive/busy/wedged state, upstream success/failure/arbitration/CRC
counters, frame/response/RX counts, peer count, queue losses and heap diagnostics.
Response counters distinguish passive observation from own active callbacks;
zero passive responses does not mean an active read had no answer.

- Cannot connect: check DHCP/IP and TCP 6053; check TCP 3232 separately for OTA.
  The container's `host.docker.internal` is not the device address.
- Session rejected: check the default read lock, duration, current request,
  address conflict or wedged state. Do not bypass these vetoes.
- Transport deadline or disable while queued: upstream cannot cancel its queue;
  rearming requires reboot. An already started handshake may finish. See the
  [protocol limitations](../research/protocol.md).
- Capture gaps, disconnects or reboot: pending bytes become fragments and replay
  synchronizes again at SYN. No reconnection silently retries reads or rearms.
- A callback without a complete raw counterpart can occur at capture boundaries;
  see the [hardware record](../research/hardware-validation.md#decoder-validation-stage-4).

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
