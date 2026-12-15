# Remaining work

Stage 5 acquisition has short read-only hardware validation; startup cadence,
broader groups and the remaining command-confirmation paths need qualification.
Write evidence and its limits are in the [hardware record](research/hardware-validation.md).
Real writes and new active experiments require explicit authorization.

- Prioritize identification of the native energy counter corresponding to
  [U7.1 TOTAL](research/hardware-validation.md#user-menu); establish its register,
  encoding and scale before exposing energy data. Capture navigation into that
  menu during the next grouped IHM intervention; reuse the
  [bounded read results](research/protocol.md#native-energy-total-research).
- Apply the [control exposure policy](docs/entities.md#control-exposure-policy):
  installer-only parameters remain read-only, including T ANTB. Decide whether
  further installer diagnostics belong disabled by default in the standard package.
- Confirm [candidate SILENT `0b21`](research/hardware-validation.md#silent-generic-register-trial)
  ON/OFF on the IHM; generic write adoption and independent read-back are validated.
  After IHM correlation, add the typed control and standard HA switch.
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
- Qualify firmware read-back confirmation of Boost ON and sustained activation
  during heat demand; the [IHM activation evidence](research/hardware-validation.md#boost-write-trial)
  already includes automatic return to OFF after manual activation.
- Validate typed controls only in specifically authorized experiments; resolve
  automatic clock/holiday confirmation before claiming complete control coverage.
  Reuse the [validated single clock correction](research/hardware-validation.md#clock-write-validation).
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

## Research after ebusd functional parity

- Investigate the near-identical upper and lower tank temperature readings
  (`6313` and `6413`).
- Identify the binary shower availability indicator.
- Identify the five-level energy content indicator and determine its meaning.
- Investigate additional registers relevant to usable hot water capacity.
