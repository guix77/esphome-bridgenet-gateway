# Distribution readiness

Version 0.1.2 retains Standard and optional Developer package installation.
The repository also provides a static Standard Aquanext installer and a GitHub
Web workflow for one public ESP32-C6 build and tag-gated Pages publication,
with independent Checks and Packages workflows. Current
commands and publishing behavior are described in the
[developer reference](../docs/development.md#distribution-packages).

The owner requested comparison with the local Aldes project. Its 13-variant
release matrix and repeated build/validation jobs are unnecessary here. BridgeNet
uses a single Standard Web image. Developer remains a package extension and is
covered by schema checks and public-tag package resolution. Checks does not compile firmware; compilation belongs exclusively to Web. Release checks retain encryption,
slot headroom, public references, manifests and dependency notices.

## Remaining work

- Publish an aligned `v0.1.2` tag and run the public empty-cache package validation.
  A pre-existing tag pointing to older code cannot validate these sources.
- Enable GitHub Actions as the Pages source and publish the first tagged release.
- Verify initial C6 USB installation, Wi-Fi/API provisioning, encrypted OTA and
  Device Builder adoption on hardware before declaring that path qualified.

No existing tag was moved and no device was flashed as part of this work.
Automated build/schema results do not establish hardware installation or recovery.
The [TODO](../TODO.md#distribution-and-localization) is the task index.
