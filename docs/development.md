# Development

Follow [AGENTS.md](../AGENTS.md) for scope, documentation ownership, hardware
invariants and external communication. Keep the original functional contract in
[reference](../reference/README.md); keep evidence in [research](../research/README.md).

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
Cross-language capture validation is described in [usage](usage.md).
After a firmware build, `python3 tools/dev.py test-timezone` runs the publication
and control tests against that build's pinned ESPHome calendar and timezone
implementation, with libc left in UTC as on the ESP32. These cover winter/summer,
DST gaps/folds, runtime replacement (including UTC), timezone readiness and clock
drift. Host adapters alone cannot validate the embedded conversion path.
A build or replay cannot replace the specific hardware observation needed for a
compatibility claim. Do not introduce arbitrary long-running tests.

The local Standard entry point is `bridgenet-gateway.yaml`. Add optional Developer
and personal overrides in ignored `bridgenet-gateway.local.yaml`, following
[package composition](configuration.md#packages-and-optional-profiles). Pass
`--config-file bridgenet-gateway.local.yaml` consistently to config, build, verify,
logs and authorized OTA. Build receipts bind the selected YAML and source hashes.

A profile-free composition can be checked without compiling with
`python3 tools/dev.py config --config-file PATH`. That command mounts the selected
YAML alongside the tracked root;
includes resolve from `/config`. Build/deploy selections must be root-level files
and retain the default gateway name/build location. Firmware references are staged
for future publication; checkout-backed schema checks must override remote sources
instead of resolving an older tag.

Validate package isolation and Web policy against the pinned ESPHome schema with:

```sh
uv run --locked python tests/check_packages.py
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

## Maintaining evidence and contributions

Record device, source revision, hypothesis, method, result and limitations in the
existing relevant research document. Retain minimal byte-level excerpts when
needed for independent reproduction, with original hashes and transformations.
Keep routines, session summaries and machine-specific diagnostics out of Git.
For bug investigations, use the relevant issue rather than creating duplicate
research files. Update TODO with remaining work only and CHANGELOG with version
changes. Preserve upstream licences and attribution. Do not send external
messages without explicit maintainer approval.
