# Agent guidelines

## Scope and validation

- Keep work focused. Reuse existing code/evidence and tools; avoid unrelated
  refactoring, speculative features and unnecessary abstractions or scripts.
- Keep version 0.1.3. Use targeted, proportionate checks; stop once the requested
  behavior is established. Documentation-only work normally needs link,
  consistency and privacy checks, not tests, builds, device access or OTA.
- Do not run local validations already covered by GitHub CI; rely on the CI
  results for those checks.
- Distinguish automated results, observed facts, owner/community reports and
  hypotheses. A build or replay does not establish hardware compatibility.
- Follow [development](docs/development.md) for builds, evidence and contributions.
  Record successful bounded trials in the existing hardware record and update TODO;
  do not automatically create reports or publish capture excerpts.
- When asked to commit, create one commit for the requested work. Complete
  validation and related documentation first, including post-OTA evidence when
  deployment is requested. Do not create a second validation/documentation commit.
- Create, move or push release tags only when explicitly requested by the owner.
- Corrective issue commits use `Fixes #<number>`; partial work uses `Refs #<number>`.

## BridgeNet invariants

- Normal continuous acquisition of the existing Standard YAML profile is owner
  authorized. Preserve its read allowlist, intervals, passive preference and
  transaction spacing; justify acquisition-strategy changes before modifying them.
  Component defaults remain passive. Capability is not write authorization.
- Real bus writes require explicit owner approval. Explicit research reads also
  require a bounded read session; research writes additionally require a separate
  bounded write session. Both start closed and never rearm automatically.
- Preserve Developer session semantics: `session 0` pauses normal reads and closes
  both sessions; `resume` restores reads without arming either. Research expiry and
  closing a write session leave normal reads running. No temporary OTA is needed
  just to open/close installed Developer sessions.
- Never send scans `203a`/`203b` or reset `2034` during routine checks. Observing them
  is allowed. Generic research bypasses the normal profile read allowlist, but raw
  requests need bounded research authorization plus write authorization unless
  non-modifying syntax is established; a caller's read-only claim is insufficient.
- Standard and Web distributions expose no research API. Developer is explicit,
  works without a profile and may add periodic HA measurements through the common
  scheduler. Local and distributed packages share their functional definitions.
- Every entity disabled by default in Standard must be enabled by default in its
  matching Developer package, including future additions. Use metadata-only
  overrides; never duplicate entity definitions or acquisitions.
- Keep the upstream transport pinned unless reproducible necessity requires a
  change. The supplied Aquanext reference, not the Nimbus catalogue, is the contract.
- Use `tools/dev.py` for config/build/verify/ota/logs. Separate build and deployment;
  never use `esphome run`. Use explicit LAN IPs, local Colima without changing the
  global context, `uv run --locked`, existing pins and the three existing secrets.
  Do not install a Dashboard. Preserve the naming defaults in packages/base.yaml.
- API and OTA share the API key; never add an OTA password. USB is for initial
  installation/recovery; ordinary updates use Docker CLI OTA. Never expose secrets,
  private captures, firmware or dumps; never mount backups/ in Docker, overwrite
  the original dump or restore without checking its original SHA. Follow
  [installation and recovery](docs/installation.md).

## Information ownership and communication

Each type of information has one destination. Apply this table when adding or
editing content; move misplaced information instead of duplicating it.

| Information | Authoritative destination |
|---|---|
| Gateway introduction, installation/use entry points | `README.md`: short and user-facing; advanced links near the end |
| Supported models, tested adapter and feature overview | Supported-device sections in `README.md`; no device-specific framing in the gateway introduction |
| Current use, settings, entities, developer tools, architecture and contribution workflow | `docs/`; no experiment results, hypotheses or future validation plans |
| Protocol findings, observations, experiments, validation results/limits, hypotheses and deferred investigation | Existing relevant topic in `research/` |
| Supplied original data and wording | `reference/`; preserve originals |
| Concrete remaining actions | `TODO.md`: brief task links to their details; no evidence, methods or exploratory backlog |
| Version history | `CHANGELOG.md` |
| Agent organization and authorization rules | This file |

Before finishing a documentation change, check every changed paragraph against
this table and check its relative links. Keep one authoritative statement of each
fact; other locations link to it. Correct misplaced content at its source rather
than appending organizational rules. Do not persist session
summaries, routine test/build reports or detailed untested plans. Capture
publication follows [provenance rules](research/captures/README.md).
Moving or listing work never authorizes device experiments or writes.

- Write code, comments, docs, tests, logs, CLI text, commits and technical messages
  in English; converse with the owner in French. Preserve evidence wording when
  translation is unsafe. README localization gates remain in TODO.
- Never create/edit/post external issues, comments, discussions or community
  messages without explicit maintainer approval; prepare reviewable drafts first.
  Issues hold reproducible bugs/accepted work; discussions hold authorized community
  exchanges. Preserve licences and attribution under [third-party notices](THIRD_PARTY_NOTICES.md).
