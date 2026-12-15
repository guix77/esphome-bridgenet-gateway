# Changelog

## Unreleased

- Add a bounded shared acquisition scheduler, passive register cache, per-register
  poll/freshness/timeout settings and configurable provisional request spacing.
- Add typed setting/clock/holiday commands with an independent default write lock,
  explicit sessions, serialized verification and no application write retries.
  Passive cache checks are recorded; active cadence, grouped reads and real
  writes remain hardware-unverified. Version remains 0.1.0.

- Reorganize English reference documentation, protocol/hardware research and
  capture provenance; preserve the original ebusd/HA evidence unchanged.
  No firmware behavior or version change.

## 0.1.0 — 2026-12-15

- Establish the pinned Docker/ESPHome gateway and encrypted API/OTA workflow.
- Add passive UART capture, diagnostics, offline replay and register comparison.
- Add explicitly armed, allowlisted synchronous and deferred reads; keep active
  reads locked by default and omit write/arbitrary-hex actions.
- Add generic BridgeNet register-list decoding with raw unknown preservation
  and a small separate Aquanext validation profile.

Hardware coverage and qualifications are recorded in
[research](research/hardware-validation.md), not implied for other devices.
