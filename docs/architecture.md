# Architecture

```text
Stick UART → pinned eBUS transport → BridgeNet structural decoder
      │                  │                    │
      └──── capture and callbacks ────────────┘
                          ↓
                encrypted ESPHome API logs ↔ host CLI/replay
                                              ↓
                                  small Aquanext validation profile
```

The firmware component under components/bridgenet/ instruments the unmodified
eBUS hub, enforces read policy and exports bounded events. The transport handles
framing, CRC, escaping, arbitration, echo, ACK/NAK, retries and timeouts. Its
payload limit is 32 bytes; upstream callbacks and vectors still allocate.
A read-only entity layer publishes from the shared cache; the full Aquanext
semantic/control catalogue is not yet implemented.

## Structural decoder

`decoder.h` is allocation-free and independent of ESPHome; `payload.py` is the
equivalent offline implementation. See [protocol research](../research/protocol.md)
for wire layouts, width-class evidence, masks and unknowns. The decoder retains
order, duplicates, flags, raw offsets, limits and availability. Unknown meaning
with known width permits extraction. Unknown width stops at the affected entry,
retaining an inspectable prefix and the raw tail. Consumers must check aggregate
status before using a partially decoded result as semantic state.

`aquanext.py` applies only a small, explicit temperature validation profile from
the supplied CSV. Width does not imply signedness, BCD, scaling, units or sentinel
meaning. Device keys are numeric; no master/slave aliases or Nimbus topology are
assumed. A synchronous read uses its responding slave; a broadcast uses its
source master. Broadcast requests do not identify the register owner.

## Capture contract

JSONL v1 records include Mac UTC, connection identity, firmware boot/sequence,
32-bit monotonic milliseconds, kind/status, addresses, command and raw hex.
The host adds gap/connect/disconnect markers. Firmware boot IDs and sequence
numbers expose discontinuities. The event queue has 64 entries, with up to 32
payload bytes and 32 request-context bytes per entry; drops increment a counter.
Formatting and decoding occur while draining the queue, not in UART callbacks.
The acquisition cache retains only current register state and diagnostic timestamps;
no persistent history or flash capture storage is used.

Logical frame and successful own-read records embed `decoded`, containing
`status`, `consumed`, and compact `entries`:

```text
[id, offset, width, flag_or_minus_one, has_limits, available, request_only]
```

Values/reply offsets refer to `hex`; observed `2020` reply entries refer to
`query`, because their values belong to the request. Request-only entries have
no values. `query` preserves synchronous request bytes. Passive reply context is
accepted only when source/destination and command match the preceding callback
frame; missing read context produces `invalid_request`.

Each embedded result shares its parent event's sequence number. Unsupported
commands and errors retain raw data. Replay reports unfinished bytes as fragments
at capture end, gap, connection boundary or reboot. Original timings are not
simulated. The public wire excerpts remove timing metadata and therefore cannot
substantiate timing claims.

## Acquisition and typed commands

`acquisition.h` provides a fixed 32-entry register cache, 22 configured poll slots
and 16 application read jobs, each with up to four explicit request IDs. Duplicate
readers share an existing pending transaction; overflow is reported instead of
creating another identical read. One typed write may be pending. Three explicit
reads can precede a due background job; write admission similarly yields to reads
after a bounded streak. No application backlog is copied into the upstream queue.
The generic decoder remains separate from the Aquanext profile in `aquanext.h`.

Normal acquisition and research authorization are distinct. With explicit
`continuous_acquisition` configuration, the standard poll list runs after boot
without an API client or renewable lease. Explicit research reads still require
a 1–300 second read session; writes additionally require a separately armed
1–300 second write window and owner approval. Neither window is restored at boot
or opened by normal polling. Existing allowlists, freshness checks, spacing,
priorities and confirmation rules apply to both paths through the same scheduler.

Research-session expiry removes its explicit work while retaining normal periodic
jobs, including a poll shared by an explicit waiter. Closing a write window leaves
normal reads running. Explicit `session 0` pauses the normal path too; `resume`
restores it without authorizing research or writes. A session while paused runs
only explicit work, so protocol experiments can still isolate bus traffic without
changing the configured poll profile. Pause/resume preserves poll deadlines.

Only complete valid decodings from explicit profile sources update the cache:
master `77` broadcasts in `2010`/`200f`/`200e`, or synchronous `2000` replies from
`7c`. The profile binds known master/slave observations explicitly. Incoming
`2020` announcements are retained in raw records but do not establish adoption
or refresh observed state. Our own TX echo never becomes a cache observation.
The SIN replacement and invalid documented enum values remain unavailable rather
than becoming usable fresh values; untyped composite pieces retain raw meaning.

Value and limit timestamps are separate. Unchanged observations refresh values;
malformed frames do not. Failed reads retain the last valid value/age and record
the attempt/failure. Cache snapshots expose provenance, freshness, availability,
raw value/limits, flag, last attempt/failure and consecutive failure count.
The read-only publisher consumes these states without introducing new reads.

Application jobs can expire or be removed before admission. Pausing an in-flight
normal poll stops new admission and lets that poll drain before becoming passive.
It does not cancel the upstream queue. Cancelling an admitted explicit transaction
retains the conservative reboot requirement; transport deadlines and address
conflicts stop normal acquisition as well as research/write admission. Late callbacks
do not revive expired work. Late valid observations can refresh state without
being correlated to a timed-out request.

Typed write requests carry only allowlisted setting IDs or structured clock/
holiday fields. They share the transport gate, never batch and never receive
application retries. Upstream handshake/retry behavior is unchanged. The log
separates intent (`write_request`) from admission, sending and confirmation
(`write_result`). A subsequent supported state observation must advance the
cache revision and match the requested value to confirm a setting; old cache,
ACKs, empty replies, TX echo and command announcements are insufficient.
Verification reads use the same read queue. A matching observation establishes
the reported state, not exclusive causality. Clock/holiday confirmation is not
implemented because reliable profile-specific confirmation evidence is missing;
these operations finish unconfirmed after sending unless cancelled/failed earlier.

## Read-only publication

The main ESPHome device owns gateway diagnostics; the Aquanext sub-device uses
`via` and owns the 19 original read-only business entities. publication.cpp consumes
current cache state independently of acquisition and raw export. Three bounded
raw-message states cover non-register error/clock/holiday observations. See the
[entity reference](entities.md) for publication behavior and
for information intentionally kept internal until definitive controls exist.

### Last valid publication versus operational freshness

Home Assistant retains the last valid value observed in the current gateway boot.
Age alone never clears a published measurement, enum, error, date or binary state.
Failed reads, unavailable/sentinel values, malformed telegrams and incoherent
composites do not replace a valid publication. Never-observed entities remain
unknown. An explicit semantic withdrawal still applies: an observed holiday stop
sets Holidays active to false and clears Holiday end because no end date exists.
No observation is synthesized, extrapolated or restored from a command intent.

Internal cache timestamps, availability, revision, failure status and `fresh()`
checks remain authoritative for poll scheduling, cache reuse, fresh reported
limits, write confirmation and future automatic decisions. A retained HA value
does not make the internal observation fresh or usable for a decision. Entity
declarations therefore have no expiration setting; acquisition `max_age`, read
timeouts, retry/backoff, bounded sessions and confirmation deadlines are unchanged.
The publisher does not initiate a bus read or change acquisition frequency.

Each accepted passive `2070` observation is converted using ESPHome's parsed
timezone and published immediately, even when its calendar fields match the
previous broadcast. The value is the observed device timestamp, not a running
clock. An invalid date preserves the last valid timestamp. Raw packet export
retains its original resolution and trailing bytes independently of publication.
