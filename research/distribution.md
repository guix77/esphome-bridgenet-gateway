# Distribution readiness

ESPHome package installation is available at version 0.1.0. The Web installer,
public firmware artifacts and update manifests remain to be delivered and
hardware-qualified. Current package behavior is described in the
[developer reference](../docs/development.md#distribution-packages).

## Remaining work

- Check remote package resolution from an empty cache with aligned package and
  component revisions.
- Deliver the Standard Web installer, release artifacts and manifests. Verify
  C6 USB provisioning, per-device encrypted OTA, Device Builder adoption and
  firmware size before declaring that installation path available.

Existing declarations and schema checks do not establish these hardware results.
No Dashboard installation or device experiment is implied by this record.
The [TODO](../TODO.md#distribution-and-localization) is the task index.
