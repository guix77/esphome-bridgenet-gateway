# Development

Follow [AGENTS.md](../AGENTS.md) for scope, documentation ownership, hardware
invariants and external communication. Keep the original functional contract in
[reference](../reference/README.md); keep evidence in [research](../research/README.md).

## Local checkout

The tracked `bridgenet-gateway.yaml` selects Standard with checkout-backed
components. It shares the same functional packages as remote installations;
`component_source` is the only source-selection difference. Keep Wi-Fi and the
API key in ignored `secrets.yaml` using the existing three-key layout.

Use ignored `bridgenet-gateway.local.yaml` for personal changes. To extend the
tracked local configuration:

```yaml
packages:
  device: !include bridgenet-gateway.yaml
```

Add Developer as described in its [installation section](developer.md#install-the-extension).
Alternatively, use the complete [remote-package YAML](installation.md#esphome-packages-installation)
as your private `.local.yaml`; do not override `component_source` with a local
path when testing the public package path.

Pass `--config-file bridgenet-gateway.local.yaml` consistently to config, build,
verify, logs and authorized OTA. Build receipts bind the selected YAML and source
hashes. The naming convention identifies the gateway firmware; Aquanext remains
the separate equipment sub-device rather than the root configuration name.

A profile-free composition can be checked with
`python3 tools/dev.py config --config-file PATH`. That command mounts the selected
YAML alongside the tracked root, so includes resolve from `/config`. Build/deploy
selections must be root-level files and retain the default gateway name/build
location. Keep personal configuration and resolved logs private.

## Proportionate validation

Select checks for the actual change. Documentation changes need consistency,
relative-link and privacy checks; they do not normally justify tests, firmware
compilation, network access to the device or OTA. Reuse existing evidence rather
than repeating routine test/build reports in documentation.

For decoder/read-policy behavior, use targeted tests or the existing suites:

```sh
uv run --locked pytest
python3 tools/dev.py test
```

The second command includes the Python suite plus native C++ policy and production
component tests, including a core-only executable that neither includes nor links
Aquanext, so running both consecutively is normally redundant. Tests use
simulated transport and public/synthetic fixtures without contacting equipment.
Cross-language capture validation is described in the
[Developer guide](developer.md#passive-capture-and-offline-analysis).
After a firmware build, `python3 tools/dev.py test-timezone` runs the publication
and control tests against that build's pinned ESPHome calendar and timezone
implementation, with libc left in UTC as on the ESP32. These cover winter/summer,
DST gaps/folds, runtime replacement (including UTC), timezone readiness and clock
drift, with fixed and dynamic timezone modes and queued correction checks. To run
against a separate checkout of the pinned ESPHome sources, set
`ESPHOME_SOURCE_DIR` to the directory containing `esphome/`. Host adapters alone
cannot validate the embedded conversion path.
A build or replay cannot replace the specific hardware observation needed for a
compatibility claim. Do not introduce arbitrary long-running tests.

Validate package isolation and Web policy against the pinned ESPHome schema with:

```sh
uv run --locked python tools/dev.py check-packages
```

This uses synthetic credentials and checkout-backed public references, validates
Standard/Developer and profile-free compositions, and checks customized builds
leave the stock update channel. It neither compiles nor contacts the equipment;
it does not establish real Device Builder adoption or remote-tag availability.

## Firmware build and verification

When firmware changes actually require it:

```sh
python3 tools/dev.py config
python3 tools/dev.py build
python3 tools/dev.py verify
```

`build` compiles and verifies; standalone `verify` rechecks an existing receipt.
Logs and the receipt stay in `.esphome/`. Input and binary hashes prevent OTA of
a stale build; the private receipt includes hashes of secret inputs, not values.
Personal config and build stdout are saved in `config.log` and `build.log`;
stderr diagnostics are saved separately in `config.stderr.log` and
`build.stderr.log`. These logs stay private, including on failure. Package
checks invoke ESPHome directly inside its container, parse only that process's
stdout, and show both output streams on failure. Their staged configurations
contain only synthetic credentials; they never read personal configuration.
Verification checks encryption flags, tool/component dependency locks, original
backup integrity, factory size and two OTA slots with at least 10% headroom.
Do not publish binary images or resolved config/build logs.

ESPHome runs through the pinned ARM64 container with Colima. The build uses the
native ESP-IDF builder, not PlatformIO, although the platform version remains
explicit for upstream compatibility. Framework components and its Python environment
are checked against dependencies/. Host tools use uv.lock. The Compose mounts
are deliberately narrow; do not add backups/ or a whole-repository mount.
`BRIDGENET_DOCKER_CONTEXT` selects a context for this command without changing the
global context. Do not install a permanent service or expose container ports.

Deployment is a separate, authorized action following [installation](installation.md).
No new stage, experiment, register search or write is implied by documentation work.

## Distribution packages

`packages/distribution.yaml` defines provisioning, adoption and stock update
policy. `packages/aquanext/distribution.yaml` assembles Standard with that layer;
`firmware/aquanext.yaml` supplies its versioned public/adoption reference.
Developer is excluded from this assembly and remains a personal package addition.

The distribution configuration uses Wi-Fi provisioning and a per-device API key.
Native OTA requires encryption using that key. HTTPS updates use the
variant-specific manifest URL declared by the common package. Device Builder's
non-empty `name` substitution suppresses stock update offers after adoption,
including when Developer is subsequently added; personal configurations use their
own builds. This configuration is separate from the currently available
[package installation](installation.md#esphome-packages-installation).

The static installer is in `site/`. Public artifacts are generated separately
from personal builds, without mounting secrets, personal YAML or backups:

```sh
uv run --locked python tools/dev.py web-config
uv run --locked python tools/dev.py web-build
```

The build uses the versioned ESPHome image and writes only to
`.esphome/web/` and its separate Docker cache. It builds Standard Aquanext,
uses the public dependency lock `dependencies/esp-idf-web.lock.yaml`, checks
provisioned encryption and OTA slot headroom, and bundles manifests,
source archives and notices. Public validation and build failures include their
ESPHome diagnostics in the command output; these configurations have no personal
credentials. It never uploads to a device. Native OTA images and
merged USB images are separate artifacts.

Public lock verification compares the parsed dependency graph, including versions,
component hashes, sources, direct dependencies and target. The local Improv path
must match the generated manifest and remain inside the public library cache.
That path and the generated manifest fingerprint vary with the workspace; neither
is a portable dependency pin. Dependency drift reports a YAML diff in CI.
The reference lock is never copied over the resolved build lock before checking it.

Three GitHub workflows separate validation and publication:

- **Checks** (`checks.yml`): host tests and package schemas on pushes and
  pull requests, without firmware compilation. Native tests run on the host;
  schemas run in a separate `ghcr.io/esphome/esphome:2026.11.0` container job,
  invoking `python3 tests/check_packages.py` and `python3 tools/web.py web-config`
  directly, without nested Docker or Compose. It can also be run manually.
- **Packages** (`packages.yml`): resolve Standard and Standard + Developer from
  separate empty caches, requiring the published version tag to match the checkout.
  It runs independently on version-tag pushes and can be run manually on a tag.
  It invokes `python3 tools/check_public_tag.py` in the same ESPHome image, with
  synthetic credentials and a separate temporary data directory for each profile.
- **Web** (`web.yml`): on version tags, run its own tests, package schemas and
  version check, then build Standard Aquanext once and publish Pages. It does not
  call or wait for the other workflows.
  A manual run on a branch validates and builds without publishing or checking an
  unpublished tag; a manual run on a version tag includes publication.
  Its native tests run on the host; validation and firmware run directly in
  separate jobs using the same ESPHome image. Firmware waits for both test jobs.

For local public checks and builds, `tools/dev.py` starts one ESPHome container
around the same Python entry points used by CI. It mounts the required tracked
sources and only the selected public working directory under `.esphome/`, without
personal YAML, `secrets.yaml`, private build/log directories or `backups/`.
To resolve an existing public version tag locally, use
`uv run --locked python tools/dev.py check-public-tag` from that tag's checkout.

Configure the repository's Pages source as GitHub Actions before publishing.
The workflows never move or create tags.

The separate Stale workflow runs daily or manually to maintain inactive issues
and pull requests. It uses the pinned action's default delays: mark stale after
60 days of inactivity, then close after another 7 days without activity.

Release readiness and remaining validation are tracked in
[distribution research](../research/distribution.md).

## Maintaining evidence and contributions

Record device, source revision, hypothesis, method, result and limitations in the
existing relevant research document. Distinguish automated results, local bus
observations, owner IHM/HA reports, external-device reports and hypotheses. An ACK
or local echo alone is not device adoption; independent device bus read-back is
sufficient for established register semantics. Ask for IHM verification when
semantics are uncertain, bus evidence is insufficient/contradictory or the
objective concerns displayed state. Approval for real writes remains required.
Use short, purpose-specific hardware checks without an arbitrary endurance gate;
software pad readings are not electrical measurements.

After a successful bounded trial, update the existing hardware record concisely
and remove completed work from TODO. Do not create a detailed report or publish
capture excerpts automatically. Keep minimal byte-level evidence only when needed
to reproduce a defect or preserve necessary protocol evidence, with original
hashes, explicit transformations and anonymization under the
[capture rules](../research/captures/README.md#reproduction-and-provenance).
Never duplicate fixtures or publish full private captures. Do not persist routine
test/build reports, session summaries, machine-specific context or detailed plans
for untested ideas; investigate further only when unexpected results justify it.

Keep bug investigations in their authorized issue, not duplicate research files.
TODO holds remaining work, CHANGELOG version history, and Git retains superseded
text. Preserve original reference identifiers/wording, provenance, licences and
attributions. Shared technical writing and commits are English. Prepare reviewable
drafts for external exchanges; do not post without explicit maintainer approval.
