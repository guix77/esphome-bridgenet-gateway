# Changelog

## Unreleased

- Avoid a fixed-size buffer when formatting weekly schedule times, fixing the
  GCC format-truncation error in native CI without changing the displayed times.

- Add a Standard Aquanext ESP32-C6 Web installer and a single-image GitHub
  Actions build/Pages workflow. Preserve Standard + Developer package installation.
  Isolate public builds from personal configuration, check provisioned encryption
  and slot headroom, and bundle versioned USB/OTA manifests, sources and notices.
  Publish only from matching version tags after empty-cache public-package checks.

- Order initial Aquanext acquisition by user need: essential controls and
  setpoints, tank/outdoor temperatures, energy, secondary settings, identity/error
  history, technical diagnostics, then Developer experiments. Deferred polls wait
  for startup attempts to finish; equal-time jobs preserve admission order.
  Keep polling intervals, passive preference and transaction spacing unchanged.

- Extend confirmed optimistic presentation to Boost: display the requested state
  after transmission, then reconcile with fresh device observations or roll back
  on failure/timeout through the existing control path.

- Add Antibacterial interval as an enabled read-only diagnostic in Standard and
  Developer, with native duration units in days. Decode locally qualified P32
  values from `712b`, including the distinct 30-day code, through shared hourly
  acquisition. Record owner-confirmed Home Assistant publication and the
  17 December IHM comparisons; keep exploratory follow-up in research.

- Add one read-only Weekly schedule text sensor using passive Aquanext 2051
  announcements. Publish only complete 14-block receptions, group equal days,
  retain the last complete schedule and truncate long text to 255 characters.
  Defer editing pending a suitable native ESPHome Schedule/HA integration.

- Skip experimental Developer sensor publication when no usable sample exists,
  instead of publishing NaN. Retain the last valid value after unavailable,
  incoherent or stale samples and avoid empty-value publication logs.

- Separate common gateway/protocol research from Aquanext topics, rename the
  gateway validation record, preserve dated evidence and provenance, and reduce
  TODO to linked concrete actions with deferred research indexed by device.

- Publish Error history only once after startup reads finish, including failed
  attempts, instead of exposing intermediate aggregates. Keep the ten established
  individual P30 requests; no grouped `2002` syntax is assumed.

- Add one Error history diagnostic, disabled in Standard and enabled in Developer.
  Acquire the ten documented P30 records once at startup through the existing
  scheduler; retain a bounded aggregate with locally correlated codes, raw unknown
  identifiers, valid dates and explicit missing entries. Add no periodic refresh,
  automatic retry or change to active-error handling or raw write authorization.

- Keep Power, Heating mode, Schedule mode, Preheat, Antibacterial and Silent at
  their requested HA state after successful transmission until fresh confirmation
  or the existing timeout. Restore the latest real state, or unknown, on failure
  or cancellation. Preserve protocol caches, write validation, the single write
  slot and verification reads; add no command resend and leave holidays unchanged.

- Add 29 enabled experimental Aquanext Developer sensors for the 16 December
  temperature/state and AF/D8 candidates, using periodic shared-cache acquisition
  and coherent D8 word pairs. Extend the existing read allowlist declaratively
  for Developer without changing Standard reads, data validation or write policy.
  Enable Main board firmware version by default in Standard as well as Developer.

- Add the native ESPHome Restart button to the gateway device in the shared base.

- Add Main board firmware version as a diagnostic text sensor, enabled by default in Standard
  and Developer. Use a bounded startup-read list sharing the existing
  scheduler; read the exact Aquanext identity request once per boot and retain the
  version for HA reconnection without another bus transaction.

- Remove installer menu-number prefixes from HA display names, retaining internal
  component keys, documented menu references and Standard/Developer defaults.

- Enable all hidden Standard entities by default in the matching Developer package,
  including P6/P12, using enablement-only overrides without duplicate polls or
  functional definitions. Personal YAML and HA registry choices remain applicable.

- Add P6 I-M TMIN and P12 PV TSET as read-only, disabled installer diagnostics
  using startup/hourly acquisition and the existing temperature publication path.
  Record owner IHM/HA P25/P26 heating correlation; P29 register mapping remains open.

- Add Standard Aquanext U7.1 total energy and two neutral, disabled diagnostic
  subcounters using coherent unsigned DA register pairs every five minutes.
  Expand fixed polling/cache capacities to 96/128, precreate configured register
  entries, expose cache saturation and stream Developer cache exports to completion.
  Initial paired reads have a short hardware observation; differential calibration
  and component assignments remain open.

- Disable Device clock by default in Standard and add the enabled diagnostic
  Clock out of sync binary sensor. Reuse the synchronization drift tolerance,
  publish only state changes and retain the last valid comparison without changing
  acquisition or automatic clock synchronization.

- Share device packages across local and public configurations; rename the local
  entry point to bridgenet-gateway.yaml and group Aquanext packages by device.
  Keep research actions and UART capture in explicit Developer packages, and
  stage Standard-only Web provisioning/adoption packages for future qualification.

- Give holiday writes an independent 360-second confirmation window and accept
  both established stop broadcasts, without blocking other commands or retrying
  writes automatically. Make Holiday end a locally published preparation input,
  add Program holidays for explicit application, and expose Actual holiday end
  separately from the prepared date. Include native command payloads and rejection
  reasons in diagnostics. Publish holiday optimism only after successful sending,
  reconcile on confirmation, and roll back to the latest real observation on
  expiry without modifying protocol caches. Accept late device observations.

- Separate the permanent generic BridgeNet core from the optional Aquanext profile.
  Keep passive capture unrestricted; add profile-free unknown-register reads and
  bounded raw transactions. Require write authorization for every raw request
  whose non-modifying syntax is not established. Reuse the transport and scheduler,
  retain runtime session locks, and compose standard/developer/profile packages.

- Enable the standard Aquanext acquisition profile independently of bounded
  research sessions. Retain read/write capabilities across trials, with both
  authorization windows closed at boot. Add pause/resume without OTA; keep poll
  frequencies, allowlists, transport and explicit write approval unchanged.

- Add the original 19 read-only Aquanext entities and separate gateway diagnostics
  using native ESPHome `via` device ownership. Keep future control states internal.
  Publish temperatures every minute and discrete states on change, independently
  of acquisition, freshness policy and full-resolution research capture.

- Add a bounded shared acquisition scheduler, passive register cache, per-register
  poll/freshness/timeout settings and configurable provisional request spacing.
- Add typed setting/clock/holiday commands with an independent default write lock,
  explicit sessions, serialized verification and no application write retries.
  Passive cache and short individual/two-ID grouped read checks are recorded;
  normal/reduced setpoint unchanged/decrease/restore writes are hardware-validated.
  Full-profile startup lateness, broader groups and other writes remain to qualify.
  Version remains 0.1.0.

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
[research](research/gateway-validation.md), not implied for other devices.
