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
No HA entity layer or full Aquanext catalogue is implemented.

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
No persistent register history or flash capture storage is used.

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
