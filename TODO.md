# Remaining work

Stage 5 is not started. The following work requires a new user instruction;
write support and new active experiments require their own explicit authorization.

- Build an Aquanext migration matrix against the original ebusd/HA contract,
  then implement and validate the missing read-only semantics and entities.
- Resolve profile-specific unknowns needed for parity: current-mode decomposition,
  error-code applicability, clock/holiday time zones, missing/invalid values and
  device-reported limits. See [protocol questions](research/protocol.md#open-questions).
- Add controls by authorized command family only, verifying the state actually
  adopted by the device; preserve the reference's non-entity clock/holiday operations.
- After functional parity, define the bounded, auditable AI research interface
  using the existing capture/read policy and evidence model.
- After ebusd functional parity and hardware validation of the Aquanext profile,
  localize the README into FR, IT, ES, PL, DE, PT, RO, HU, NL and CS. Reassess the
  target languages at that time; do not create translations before those gates.
