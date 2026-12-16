# Agent guidelines

## Scope and implementation

- Keep work focused on the requested objective. Avoid unrelated refactoring,
  speculative features and unnecessary abstractions. Reuse existing code and evidence.
- Keep investigations, tests and builds proportionate to the change. Use targeted
  checks for changed behavior; do not repeat expensive validations without a reason.
  Documentation-only changes normally need link, consistency and privacy checks,
  not firmware tests, compilation or deployment.
- Use existing tools first. Add temporary scripts only when a necessary capability
  is missing.
- For a successful bounded hardware trial, record a concise result in the existing
  hardware record and update the TODO. Do not automatically create a detailed
  report or publish capture excerpts.
- Publish capture excerpts only when needed to reproduce a defect or preserve
  necessary protocol evidence; then follow the provenance requirements.
- Expand investigation only when an unexpected result requires it. Stop validation
  once the requested behavior is established.
- Separate automated results, observed facts, community reports and hypotheses.
  A successful build or replay does not establish hardware compatibility.
- Use short, purpose-specific hardware checks. No arbitrary endurance prerequisite.
  Distinguish software pad readings from physical electrical measurements.
- Keep version 0.1.0. Stage 5 code is implemented; remaining write families and
  acquisition cadence still need qualification. Real writes require explicit user
  authorization. Current coverage and evidence are linked from README.md.
- For write trials with established register semantics, independent device bus
  read-back is sufficient to validate adoption; a transport ACK or local echo is
  not. Ask for heater IHM verification only when semantics remain uncertain, bus
  evidence is insufficient or contradictory, or the requested objective concerns
  the displayed state. Write authorization remains required.
- For issue fixes, include `Fixes #<number>` in the corrective commit message;
  use `Refs #<number>` for partial work.

## BridgeNet invariants

- The owner has authorized normal continuous acquisition of the existing standard
  YAML profile. Preserve its read allowlist, intervals, passive preference and
  transaction spacing; justify any acquisition-strategy change before modifying it.
  The component defaults remain passive; the Standard Aquanext package explicitly
  enables normal acquisition and read/write capabilities. Capability is not write
  authorization.
- Research reads require an explicitly authorized bounded read session. Real
  writes additionally require explicit owner validation and a separate bounded
  write session. Both sessions start closed and never rearm automatically; no
  temporary OTA is required solely to open or close them. No parameter writes
  without explicit user validation.
- Preserve passive research: `session 0` pauses normal acquisition and closes both
  sessions; `resume` restores normal acquisition without arming either session.
  Research-session expiry and closing a write session leave normal reads running.
- Never send scans `203a`/`203b` or reset `2034` during routine validation.
  Observing these commands is allowed. Preserve the normal Aquanext read allowlist;
  it does not restrict generic research. Raw transactions require bounded research
  authorization, plus write authorization unless their non-modifying syntax is
  established. A caller's read-only claim is not sufficient. Generic research must
  work with no device profile loaded through the explicit Developer package.
  Standard and Web distributions must expose no research API. Developer may add
  qualified periodic acquisitions for HA history through the shared scheduler.
- Keep the upstream transport pinned; change it only for a reproducible necessity.
  The Aquanext reference is the functional contract, not the Nimbus catalogue.
- Use `tools/dev.py` for config/build/verify/ota/logs. Keep build and deployment
  separate; never use `esphome run`. Use explicit LAN IPs for network commands.
- Use local Colima without changing the global context or installing a Dashboard.
  Use `uv run --locked`; preserve dependency pins and the existing three secrets.
- Preserve the naming defaults in packages/base.yaml. API and OTA encryption share
  the existing API key; do not add an OTA password. USB is reserved for initial
  installation and recovery; ordinary updates use Docker CLI OTA.
- Never display or commit secrets, private captures, firmware binaries or dumps.
  Never mount backups/ in Docker, overwrite the original dump, or restore without
  checking its original SHA. Private paths and recovery procedure: docs/installation.md.

## Information ownership

- `README.md`: concise introduction, verified compatibility, prerequisites and
  entry points. No translations yet; localization prerequisites are in TODO.md.
- `docs/`: current installation, configuration, use, architecture and development.
- `research/`: protocol analyses, experiments, negative results, hypotheses and
  hardware evidence. Keep observations separate by device and evidence level.
- `research/captures/`: minimal reproducible excerpts with provenance and explicit
  transformations. Preserve relevant bytes/timing; anonymize identifying fields.
  Never publish complete private captures. Do not duplicate existing fixtures.
- `reference/`: supplied original ebusd/HA contract and provenance. Preserve exact
  data, identifiers and original wording when translation could alter evidence.
- `TODO.md`: concise, actionable remaining work. Link to evidence instead of
  copying it; remove completed tasks and keep history out.
- `CHANGELOG.md`: version history, not research or task tracking.
- GitHub issues: reproducible bugs and accepted work. Discussions: community
  exchanges, research and hardware feedback, when authorized by the maintainer.

Maintain one authoritative location per fact. Update or consolidate existing
material before creating a document. Reference docs describe current behavior;
research stores evidence. Do not persist session summaries, routine test/build
reports or detailed plans for untested ideas. Git history retains superseded text.

## Language and external communication

- Write code, comments, documentation, tests, logs, CLI text, technical messages
  and commit messages in English. Conversation with this user stays in French.
  Preserve original evidence and quoted reference data when translation is unsafe.
- Never create, edit or post external issues, comments, discussions or community
  messages without explicit maintainer approval. Prepare a reviewable draft first.
- Keep provenance, licences and attributions for adapted material. Sources and
  redistribution requirements are in THIRD_PARTY_NOTICES.md.
