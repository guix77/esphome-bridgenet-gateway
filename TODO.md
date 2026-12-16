# Remaining work

Stage 5 acquisition has short read-only hardware validation; startup cadence,
broader groups and the remaining command-confirmation paths need qualification.
Write evidence and its limits are in the [hardware record](research/hardware-validation.md).
Real writes and new active experiments require explicit authorization.

- Complete HA checks of installer diagnostics.
- Confirm [Silent `0b21`](research/hardware-validation.md#silent-generic-register-trial)
  ON/OFF on the IHM during that intervention; generic write adoption and independent
  read-back are already qualified.
- Qualify still-unobserved error paths and other untested state transitions on
  Aquanext. Reuse the [validated read publication](research/hardware-validation.md#corrected-publication-and-standard-acquisition).
- Complete the [Error code display](docs/entities.md#business-entities-aquanext)
  after documenting the Aquanext no-fault indication and any applicable labels;
  preserve raw codes and do not provoke faults for qualification.
- Resolve profile-specific unknowns needed for parity: current-mode decomposition,
  error-code applicability, clock/holiday time zones, missing/invalid values and
  device-reported limits. See [protocol questions](research/protocol.md#open-questions).
- Resolve full-profile startup lateness and characterize steady-state cadence;
  qualify groups beyond the validated two-register pair. See [hardware evidence](research/hardware-validation.md#active-acquisition-validation-stage-5).
- Qualify firmware read-back confirmation of Boost ON and sustained activation
  during heat demand; reuse the [IHM and HA evidence](research/hardware-validation.md#boost-write-trial),
  including automatic return to OFF after manual activation.
- Qualify 360-second holiday confirmation and optimistic reconciliation; reuse the
  [validated preparation, programming and stop adoption](research/hardware-validation.md#local-holiday-preparation-and-explicit-programming-16-december-2026).
  Validate typed controls only in specifically authorized experiments.
- After ebusd functional parity and hardware validation of the Aquanext profile,
  localize the README into FR, IT, ES, PL, DE, PT, RO, HU, NL and CS. Reassess the
  target languages at that time; do not create translations before those gates.

## Distribution after profile validation

- Qualify remote package resolution against the published tag, C6 serial
  provisioning, Device Builder adoption, encrypted OTA and public firmware size.
  Add the Web installer and release artifacts/manifests once Aquanext parity and
  hardware validation permit. Reuse the staged Standard-only distribution packages;
  Developer remains an explicit package addition.

## Research implementation and qualification

- Qualify the [native DA energy candidates](research/protocol.md#native-lifetime-energy-candidates)
  using all six words after an ordinary heat-pump-only cycle, HA source history
  and the independent meter over the same interval. Establish scale, accounting
  boundaries, source assignment and lifetime/reset behavior before adding total
  and component HA energy entities; preserve raw counts.
- Add P6/P12 read-only diagnostics, disabled by default, after confirming their
  [semantic matches](research/protocol.md#installer-parameters-and-temperature-candidates).
  Resolve P25/P26 order and P29 during convenient active-compressor observation;
  distinguish the four P32 candidates and `d140` using the
  [grouped qualification criteria](research/protocol.md#qualification-boundaries).
- Add the [main-board version diagnostic](research/protocol.md#firmware-identification)
  once extraction is qualified; keep HMI identification dependent on observed topology.
- Implement [stored error history](research/protocol.md#error-history-p30) with raw
  identifier fallback; qualify ordering, extra-slot semantics, dates/times and
  flags before model-specific labels. Keep passive active-error handling separate.
- Implement [native weekly schedule readout](research/protocol.md#weekly-schedule)
  after qualifying day names, complete blocks and common/individual-day metadata.
  Preserve existing schedule-mode control; schedule editing requires separate
  protocol qualification and write authorization. Recover precise community
  encoding attribution before claiming it.
- Add optional Developer measurements for the documented
  [temperature/state candidates](research/protocol.md#installer-parameters-and-temperature-candidates)
  and [AF/D8 values](research/protocol.md#other-cumulativevariable-registers), with
  neutral names, raw decoding context and no unqualified lifetime-counter units
  or state classes. Reuse the generic reader/cache; define sampling without
  automatically enabling new polls for standard users. Compare deltas and
  histories during ordinary use to establish units, pairing and reset behavior.
- Investigate the near-identical upper/lower readings (`6313`/`6413`) and correlate
  existing candidate histories for [usable hot water](research/protocol.md#remaining-hot-water-availability),
  including the binary shower and five-level energy-content indicators. Reopen
  archived API/app/firmware leads only for concrete menu-to-wire evidence, an
  authorized compatible gateway trace or an actionable external discovery.
  Any derived stored-heat/shower estimate must be labelled and calibrated against
  real draws separately from a native device value.
- Improve optimistic state for existing HA controls after successful transmission:
  retain requested state until fresh confirmation, roll back on failure/timeout,
  preserve validation and add no automatic retransmission. Existing holiday
  optimism is already implemented; its hardware reconciliation check remains above.
