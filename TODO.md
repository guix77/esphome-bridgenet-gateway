# Remaining work

Open work only. Current functions are documented in [docs](docs/README.md);
qualification and limits are indexed in the
[hardware record](research/hardware-validation.md#qualification-summary).
Real writes and active experiments require explicit authorization.

## Aquanext validation and behavior

- Complete HA checks of installer diagnostics and Clock out of sync, including
  ownership, enablement defaults and retained/initially unknown states. Reuse the
  [P6/P12 startup/API observation](research/hardware-validation.md#p6p12-standard-acquisition-after-ota)
  rather than repeating that acquisition check.
- Confirm [Silent `0b21`](research/hardware-validation.md#silent-generic-register-trial)
  ON/OFF on the IHM during that intervention.
- Qualify still-unobserved error paths and other untested state transitions on
  Aquanext. Reuse the [validated read publication](research/hardware-validation.md#corrected-publication-and-standard-acquisition).
- Complete the [Error code display](docs/entities.md#business-entities-aquanext)
  after documenting the Aquanext no-fault indication and any applicable labels;
  preserve raw codes and do not provoke faults for qualification.
- Resolve profile-specific unknowns needed for parity: current-mode decomposition,
  error-code applicability, remaining clock/holiday semantics, per-register
  missing/invalid values and device-reported limits. See [protocol questions](research/protocol.md#open-questions).
- Resolve full-profile startup lateness and characterize steady-state cadence;
  qualify groups beyond the validated two-register pair. See [hardware evidence](research/hardware-validation.md#active-acquisition-validation-stage-5).
- Qualify firmware read-back confirmation of Boost ON and sustained activation
  during heat demand; reuse the [IHM and HA evidence](research/hardware-validation.md#boost-write-trial).
- Qualify 360-second holiday confirmation and optimistic reconciliation; reuse the
  [validated preparation, programming and stop adoption](research/hardware-validation.md#local-holiday-preparation-and-explicit-programming-16-december-2026).

## Distribution after profile validation

- Add the Standard-only Web installer, public factory/OTA artifacts and manifests
  after Aquanext parity and hardware qualification. Qualify C6 serial provisioning,
  Device Builder adoption, credential preservation, encrypted OTA and public image
  size. Reuse the existing [distribution contract](docs/development.md#future-web-distribution).
- Qualify remote release resolution from an empty cache, keeping package and
  component revisions aligned; package installation is already available.

## Research implementation and qualification

- Qualify the [native DA energy candidates](research/protocol.md#native-lifetime-energy-candidates)
  using all six words after an ordinary heat-pump-only cycle, HA source history
  and the independent meter over the same interval. Establish scale, accounting
  boundaries, source assignment and lifetime/reset behavior; extend the
  [initial paired-read observation](research/hardware-validation.md#standard-da-energy-acquisition-after-ota)
  to changes across normal operation.
  Standard already publishes the U7.1 total and two neutral diagnostic subcounters;
  preserve raw counts.
- Confirm P29's candidate `68a0` with a simultaneous bus/IHM observation; reuse the
  [P25/P26 heating correlation](research/hardware-validation.md#p25p26-owner-ihm-and-ha-correlation-16-december-2026).
  Distinguish the four P32 candidates and `d140` using the
  [grouped qualification criteria](research/protocol.md#qualification-boundaries).
- Establish the HMI identification path from observed topology; the Standard
  [main-board diagnostic](docs/entities.md#main-board-firmware-version) is implemented.
- Qualify the implemented [Error history diagnostic](docs/entities.md#error-history)
  and its one-time startup acquisition on hardware. Establish ordering, extra-slot
  semantics, dates/times and flags before descriptive labels or further decoding.
  Keep passive active-error handling separate.
- Implement [native weekly schedule readout](research/protocol.md#weekly-schedule)
  after qualifying day names, complete blocks and common/individual-day metadata.
  Preserve existing schedule-mode control; schedule editing requires separate
  protocol qualification and write authorization. Recover precise community
  encoding attribution before claiming it.
- Qualify the implemented [Developer experimental measurements](docs/developer.md#experimental-aquanext-measurements)
  during ordinary use: correlate temperature/state histories and compare AF/D8
  deltas to establish units, pairing, rollover and reset behavior. The software
  implementation does not establish hardware qualification; preserve neutral names
  and avoid unqualified lifetime-counter units or statistics state classes.
- Investigate the near-identical upper/lower readings (`6313`/`6413`) and correlate
  existing candidate histories for [usable hot water](research/protocol.md#remaining-hot-water-availability),
  including the binary shower and five-level energy-content indicators. Reopen
  archived API/app/firmware leads only for concrete menu-to-wire evidence, an
  authorized compatible gateway trace or an actionable external discovery.
  Any derived stored-heat/shower estimate must be labelled and calibrated against
  real draws separately from a native device value.
- Qualify the implemented [optimistic control presentation](docs/entities.md#business-entities-aquanext)
  for Power, Heating mode, Schedule mode, Preheat, Antibacterial and Silent in HA:
  confirm no old-cache flash after sending, real-state reconciliation and rollback
  after timeout. Automated tests do not establish device/HA behavior. Keep the
  separate holiday reconciliation qualification above.

## Localization

- After ebusd functional parity and hardware validation of the Aquanext profile,
  localize the README into FR, IT, ES, PL, DE, PT, RO, HU, NL and CS. Reassess the
  target languages at that time; do not create translations before those gates.
