# Architecture

```text
Stick UART → pinned eBUS transport → BridgeNet structural decoder
      │                  │                    │
      └──── capture and callbacks ────────────┘
                          ↓
              bounded acquisition / raw transactions
                          ↕
                Developer encrypted API ↔ host research CLI
                          ↓
               optional device profile → HA entities
```

The permanent core under `components/bridgenet/` owns capture, structural decoding,
raw register state, scheduling, authorization and generic transactions. It builds
and runs without a device profile. `components/bridgenet_aquanext/` owns Aquanext
register policy, source/owner bindings, value validation, typed encoders and
business publication. Its small `DeviceProfile` interface supplies those decisions;
there is no profile registry or separate scheduler. Gateway diagnostics stay in
the core. Standard exposes no research API; generic and profile-specific research
actions and the UART capture observer are explicit Developer additions. Developer
may add qualified periodic measurements through the same scheduler for HA history.
Package composition is described in [configuration](configuration.md#packages-and-optional-profiles).

The pinned transport handles framing, CRC, escaping, arbitration, echo, ACK/NAK,
retries and timeouts. Its payload limit remains 32 logical bytes; upstream callbacks
and vectors still allocate. No transport source was changed.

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

`acquisition.h` provides a fixed 32-entry register cache, 24 configured poll slots
and 16 application read jobs, each with up to four explicit request IDs. Duplicate
readers share an existing pending transaction; overflow is reported instead of
creating another identical read. One typed write may be pending. Three explicit
reads can precede a due background job; write admission similarly yields to reads
after a bounded streak. No application backlog is copied into the upstream queue.
A single pending-command slot is shared by raw transactions and typed writes.
The generic decoder remains separate from `bridgenet_aquanext/aquanext.h`.

Normal acquisition and research authorization are distinct. With explicit
`continuous_acquisition` configuration, the standard poll list runs after boot
without an API client or renewable lease. Explicit research reads still require
a 1–300 second read session; writes additionally require a separately armed
1–300 second write window and owner approval. Neither window is restored at boot
or opened by normal polling. Profile allowlists constrain normal acquisition and
typed device commands; they do not constrain explicit generic research reads.
Both paths share spacing, bounded queues and priorities. Raw commands whose
non-modifying syntax is not established also require the write window; a client
cannot bypass that gate by marking bytes as a read.

Research-session expiry removes its explicit work while retaining normal periodic
jobs, including a poll shared by an explicit waiter. Closing a write window leaves
normal reads running. Explicit `session 0` pauses the normal path too; `resume`
restores it without authorizing research or writes. A session while paused runs
only explicit work, so protocol experiments can still isolate bus traffic without
changing the configured poll profile. Pause/resume preserves poll deadlines.

Raw UART/frame export is never filtered by device policy. Complete structural
register observations update the bounded cache using actual responding/source
addresses unless the selected profile explicitly supplies an owner binding or
validation rule. Without a profile, no Aquanext source, sentinel or enum is assumed.
With Aquanext, the original `77`/`7c` bindings and value checks are preserved for
its known registers. Incoming `2020` commands remain observable raw traffic and
are not treated as independent state adoption. Unknown widths and formats remain
raw; failure to decode a successful explicit research response does not turn it
into a failed transport operation. Periodic profile reads retain strict decoding.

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

Typed Aquanext writes retain the existing allowlisted encoders, value/limit checks
and read-back confirmation. The profile supplies the verification destination,
command and owner explicitly; the core does not infer them from Aquanext IDs.
Native entity commands use the same single pending slot and verification jobs,
with a per-command 30-second admission bound and no research-session arming.
Clock/holiday adoption is checked by the profile against matching post-send
device broadcasts; the generic core contains no Aquanext command identifiers.
The experimental API retains installer write capabilities; HA control exposure
follows the [read-only installer policy](entities.md#control-exposure-policy).

Generic `research_transaction` accepts a destination, command and up to 32 logical
payload bytes. It shares the pending-command slot and transport admission path;
there is no second queue or low-level UART sender. Established raw read syntax
needs the research session; every other request additionally needs the write
session. No semantic success is inferred from sending or receiving bytes.
Optional deferred-response selectors use source, command, byte prefix and a
1–60000 ms window. All matching frames are reported as candidates, then the result
is `observed` or `response_timeout`; this is correlation, not causality or adoption.
Without a deferred selector, successful transport completion is `completed` and
its synchronous response remains raw. The CLI never rearms or resends implicitly.

## Entity publication

The main ESPHome device owns gateway diagnostics; the Aquanext sub-device uses
`via` and owns the Aquanext controls and equipment diagnostics. The profile's
publication.cpp consumes
current cache state independently of acquisition and raw export. Three bounded
raw-message states cover non-register error/clock/holiday observations. See the
[entity reference](entities.md) for publication behavior and
for native control authorization, installer restrictions and optional clock synchronization.

### Last valid publication versus operational freshness

Home Assistant retains the last valid value observed in the current gateway boot.
Age alone never clears a published measurement, enum, error, date or binary state.
Failed reads, unavailable/sentinel values, malformed telegrams and incoherent
composites do not replace a valid publication. Never-observed entities remain
unknown. An explicit semantic withdrawal still applies: an observed holiday stop
sets Holidays active to false and clears Actual holiday end because no end date
exists. Holiday end is a separate, immediately published preparation input;
editing it never changes the observed equipment state or sends a bus command.
Program holidays explicitly submits its complete prepared value. After successful
holiday emission, a separate presentation overlay publishes the requested state;
protocol observations remain untouched. Confirmation removes the overlay; expiry
restores the latest real state, including unknown when never observed. Invalid
holiday frames cannot replace the rollback observation. Late valid frames update
real state normally. No protocol observation is synthesized from command intent.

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
