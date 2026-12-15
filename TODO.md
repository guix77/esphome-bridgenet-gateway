# Remaining work

Stage 5 acquisition and typed-command code is implemented; hardware validation
is pending. Real writes and new active experiments require explicit authorization.

- Build an Aquanext migration matrix against the original ebusd/HA contract,
  then implement and validate the missing read-only semantics and entities.
- Resolve profile-specific unknowns needed for parity: current-mode decomposition,
  error-code applicability, clock/holiday time zones, missing/invalid values and
  device-reported limits. See [protocol questions](research/protocol.md#open-questions).
- Validate acquisition cadence, grouped reads and typed controls on Aquanext in
  specifically authorized short experiments; resolve clock/holiday confirmation
  before claiming complete control coverage.
- After functional parity, define the bounded, auditable AI research interface
  using the existing capture/read policy and evidence model.
- After ebusd functional parity and hardware validation of the Aquanext profile,
  localize the README into FR, IT, ES, PL, DE, PT, RO, HU, NL and CS. Reassess the
  target languages at that time; do not create translations before those gates.

## Research after ebusd functional parity

- Investigate the near-identical upper and lower tank temperature readings
  (`6313` and `6413`).
- Identify the binary shower availability indicator.
- Identify the five-level energy content indicator and determine its meaning.
- Investigate additional registers relevant to usable hot water capacity.
