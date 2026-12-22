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

`acquisition.h` provides a fixed 128-entry register cache, 96 configured poll slots
and 16 application read jobs, each with up to four explicit request IDs. Duplicate
readers share an existing pending transaction; overflow is reported instead of
creating another identical read. One typed write may be pending. Three explicit
reads can precede a due background job; write admission similarly yields to reads
after a bounded streak. No application backlog is copied into the upstream queue.
A single pending-command slot is shared by raw transactions and typed writes.
The generic decoder remains separate from `bridgenet_aquanext/aquanext.h`.

Each configured poll holds one register or an explicit two-register `2000` pair.
Explicit pairs stay together on retry/failure and never depend on `group_reads`.
Freshness suppression requires both words to share a valid observation; acquisition
of one word cannot refresh the pair. Energy assembly and unsigned interpretation
belong to Aquanext, not the structural decoder or transport.

Configured poll entries are created before bus callbacks are installed; Aquanext
also creates its three passive-only register entries at profile binding. Only
registers needed by the loaded profile/configuration are reserved, not the future
research catalogue. Afterwards every entry follows the same rule: latest usable
observation plus validity/provenance, no eviction, refusal of new keys at capacity.
A refused creation latches Cache saturated. Existing keys remain writable at
capacity. Both Standard and Developer use identical fixed capacities; no dynamic
map, allocation per observation or separate cache policy is introduced.

On the pinned ESP32-C6 ABI, RegisterState is 52 bytes, Poll 28 bytes (including a
pair), and ReadJob 68 bytes. The fixed Acquisition object is 11,104 bytes including
its cache-saturation flag and startup-read list. This capacity covers the currently identified Standard
and Developer register set with discovery margin. Protocol history/schedule blocks
remain profile-specific state rather than artificial register-cache entries.

Developer cache export emits one entry per loop when queue space is available,
then a `cache_result: completed` record. The CLI waits for completion rather than
assuming a two-second export. It does not allocate a second cache-sized snapshot
or enlarge the existing 64-event queue; entries reflect their state when exported.

A bounded list of 16 startup requests feeds those same read jobs during normal
acquisition. Each entry holds at most 32 query bytes, a destination/command and
scheduled/completed flags. The profile approves exact non-modifying syntax and
parses correlated replies; structured-register decoding remains unchanged.
There is no startup-specific transport queue or unbounded allocation. Pausing an
unsent request does not complete it; an attempted/expired request is done for this
boot. The retained text sensor state is replayed by the native API on reconnection,
independently of acquisition.

Normal acquisition is independent of API clients and research leases. The core
keeps periodic jobs separate from explicit session-bound requests, including when
they share an in-flight transaction. Expiry removes only authorized explicit work;
pause stops new normal admission and preserves poll deadlines. User-facing
[acquisition options](configuration.md#acquisition-and-authorization) and the
[Developer session lifecycle](developer.md#authorization-and-session-lifecycle)
are the authoritative configuration/operation references.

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
It does not cancel the upstream queue. Normal periodic reads remain pending until
the transport callback, including while waiting for a free bus or rate-limited
arbitration retries beyond the application response deadline. No replacement job
is admitted during that wait. Completion releases the slot, and normal scheduling
continues unless explicitly paused. A pause drains the pending read without
resuming acquisition or arming research sessions. Explicit transactions and writes
retain the conservative reboot requirement after a transport deadline or unsafe
cancellation. Address conflicts stop all acquisition. Late callbacks do not revive
expired research authorization. Late valid observations can refresh state without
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

Generic transactions share the single pending-command slot and existing admission
path; there is no second queue or low-level UART sender. Deferred selectors
correlate source, command and prefix within a bounded response window, not semantic
adoption. The [Developer transaction reference](developer.md#generic-research-transactions)
defines request fields, authorization and outcomes; the CLI never rearms or resends
implicitly.

## Entity publication

The main ESPHome device owns gateway diagnostics; the Aquanext sub-device uses
`via` and owns the Aquanext controls and equipment diagnostics. The profile's
publication.cpp consumes
current cache state independently of acquisition and raw export. Three bounded
raw-message states cover non-register error/clock/holiday observations. See the
[entity reference](entities.md) for publication behavior and
for native control authorization, installer restrictions and optional clock synchronization.

ESPHome 2026.11.0 exposes mutable number traits, but the native API supplies
minimum/maximum only in `ListEntitiesNumberResponse`, not `NumberStateResponse`.
It provides no live trait-update notification to HA. Consequently the declared
HA ranges remain 40–75 °C (normal) and 16–54 °C (reduced); P4/P5 changes do not
update those controls dynamically. No reconnect workaround or new acquisition
is introduced. Existing encoder bounds and fresh per-register reported-limit
checks continue to reject invalid writes; P4/P5 remain read-only diagnostics.


### Last valid publication versus operational freshness

The [entity reference](entities.md#acquisition-freshness-and-publication) defines
HA state retention, initial unknown state and semantic withdrawal on holiday stop.
Internal cache timestamps, availability, revision, failure status and `fresh()`
checks remain authoritative for poll scheduling, cache reuse, fresh reported limits
and write confirmation. A retained HA value does not refresh a protocol sample.
The publisher does not initiate a bus read or change acquisition frequency.

Holiday optimism is a separate presentation overlay after successful emission;
it never inserts requested values into the observed protocol cache. Confirmation
removes it; expiry restores the latest real observation. Invalid frames cannot
replace the rollback sample, and late valid observations remain usable. The
prepared Holiday end input is independent of that overlay and of bus observations.
See the [holiday entity contract](entities.md#business-entities-aquanext).

Passive clock timestamp publication retains every valid observation, including
repeated dates and trailing raw bytes independently of HA visibility. The drift
diagnostic and optional synchronization use a shared epoch-based comparison,
including monotonic observation age and the native local-calendar validation.
Their defaults and publication policy are in
[clock diagnostics](entities.md#clock-diagnostics-and-synchronization).
