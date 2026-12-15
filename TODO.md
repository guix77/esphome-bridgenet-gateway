# Remaining work

Stage 5 acquisition has short read-only hardware validation; startup cadence,
broader groups and writes beyond the validated normal/reduced setpoints,
antibacterial enablement/temperature, power, Preheat, schedule mode, Green/Comfort/Fast selection and single
clock correction need qualification.
Real writes and new active experiments require explicit authorization.

- Qualify still-unobserved error paths and other untested state transitions on
  Aquanext. Reuse the [validated read publication](research/hardware-validation.md#corrected-publication-and-standard-acquisition).
  Keep future control entities unexposed until their write families are validated.
- Implement the [required Error code display](docs/entities.md#business-entities-aquanext)
  after documenting the Aquanext no-fault indication and any applicable labels;
  preserve raw codes and do not provoke faults for qualification.
- Resolve profile-specific unknowns needed for parity: current-mode decomposition,
  error-code applicability, clock/holiday time zones, missing/invalid values and
  device-reported limits. See [protocol questions](research/protocol.md#open-questions).
- Resolve full-profile startup lateness and characterize steady-state cadence;
  qualify groups beyond the validated two-register pair. See [hardware evidence](research/hardware-validation.md#active-acquisition-validation-stage-5).
- Qualify Boost activation confirmation and its observed return to OFF; see the
  [partial Boost trial](research/hardware-validation.md#boost-write-trial).
- Validate typed controls only in specifically authorized experiments; resolve
  automatic clock/holiday confirmation before claiming complete control coverage.
  Reuse the [validated single clock correction](research/hardware-validation.md#clock-write-validation).
  Extend the [heating-mode trials with continuous polling](research/hardware-validation.md#heating-mode-write-validation)
  to remaining unvalidated write families.
- After functional parity, define the bounded, auditable AI research interface
  using the existing capture/read policy and evidence model.
- After ebusd functional parity and hardware validation of the Aquanext profile,
  localize the README into FR, IT, ES, PL, DE, PT, RO, HU, NL and CS. Reassess the
  target languages at that time; do not create translations before those gates.

## Stage 6

- Add a `Sync clock` switch, disabled by default, to enable automatic device-clock
  synchronization when drift is significant, including after a power outage or
  daylight-saving transition. Define the drift threshold, time source and timezone
  policy; reuse passive `2070` clock observation and validate read-back before
  enabling automatic writes.

## Distribution after profile validation

- Provide a Web installer and ESPHome packages, following the distribution model
  of esphome-aldes-usb-gateway once Aquanext parity and hardware validation permit.
- Provide an optional developer package with YAML-configurable acquisition
  intervals (initial temperature target: 10 seconds) and research instrumentation.
  Keep acquisition, internal freshness and HA publication independent;
  research captures must retain full resolution. No firmware presets or dynamic
  API reconfiguration are planned for this validation stage.

## Research after ebusd functional parity

- Investigate the near-identical upper and lower tank temperature readings
  (`6313` and `6413`).
- Identify the binary shower availability indicator.
- Identify the five-level energy content indicator and determine its meaning.
- Investigate additional registers relevant to usable hot water capacity.
