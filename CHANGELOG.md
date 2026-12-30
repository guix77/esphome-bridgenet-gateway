# Changelog

## 0.1.4 — 2026-12-22

- Name the existing Developer `44d8/45d8` and `56d8/57d8` diagnostics Heat pump
  operating hours and Powered-on hours, with hour units and duration metadata.
- Run package validation and public Web builds directly in ESPHome 2026.11.0
  container jobs, following the Aldes validation workflow. Keep local public
  checks in a single container with narrow source and working-directory mounts.
- Show ESPHome errors from public and synthetic configurations in GitHub Actions
  logs while keeping personal configuration and build diagnostics private.
- Keep public ESP-IDF lock verification portable across local and GitHub
  workspaces while preserving dependency pins and reporting precise differences.

## 0.1.3 — 2026-12-22

- Keep equipment timezone rules explicit and configurable, and prevent the
  research CLI from providing time. Recheck queued clock corrections before
  transport admission and regenerate their target from the current UTC epoch.
- Let admitted normal reads drain through rate-limited arbitration retries
  without permanently disabling acquisition at the application deadline.
  Preserve temperature publication, retained values and bounded research gates.

## 0.1.2 — 2026-12-20

- Fix Sunday clock writes using weekday 0, and accept those device broadcasts
  for timestamp publication, drift checks and missing-clock detection.
- Decode Sunday 0 in the CLI while retaining compatibility with Sunday 7.
- Log command admission, transmission and results separately from bus traffic,
  with output deferred outside transport callbacks.

## 0.1.1 — 2026-12-18

- Recover missing device clock broadcasts through the optional Sync clock control
  after five minutes, with hourly retries while the equipment is communicating.
- Preserve the two-minute drift threshold and broadcast confirmation mechanism.
- Log accepted synchronization requests with their local target time and trigger.
- Enable Sync clock initially when no saved preference exists; preserve saved OFF.
- Hide Clock out of sync by default in Standard, retain its Developer visibility,
  and flag five minutes without valid device time after an initially unknown state.
- Suppress the generic strapping-pin warning for the Stick's configured GPIO15 TX.

## 0.1.0 — 2026-12-17

Initial release of the ESPHome BridgeNet gateway, with a Standard Aquanext
package and an optional Developer extension.

### Home Assistant

- Separate gateway and equipment devices using native ESPHome device ownership.
- Expose tank, outdoor and refrigerant temperatures, current heating state,
  setpoints and installer diagnostics.
- Control Power, Boost, Heating mode, Schedule mode, Preheat, Silent and
  Antibacterial. Display requested switch/mode states after transmission,
  confirm through fresh device observations and restore actual state on failure.
- Prepare and apply holidays through native date/time input and explicit
  Program holidays / Stop holidays actions, with confirmation and rollback.
  Keep holiday controls in the ordinary HA section rather than Configuration.
- Publish the device clock, clock-drift diagnostic and optional synchronization.
- Display the weekly schedule from complete passive announcements and acquire
  stored error history once at startup.
- Add total energy and two neutral subcounters in kWh as ordinary equipment
  entities with long-term statistics, plus the Antibacterial interval diagnostic
  in days.
- Expose main-board firmware version, gateway health diagnostics and Restart.

### Acquisition and Developer tools

- Use a shared bounded scheduler and passive cache, with configurable intervals,
  freshness, timeouts and transaction spacing. Prioritize essential controls,
  temperatures and energy before startup diagnostics and experimental reads.
- Provide optional UART capture, offline replay, register comparison and generic
  protocol tools. Preserve raw unknown values and capture provenance.
- Keep research and write sessions closed at startup, with explicit bounded
  authorization and pause/resume controls. Standard exposes no research API.
- Enable hidden Standard entities and 29 experimental measurements in Developer
  without duplicating Standard entity definitions or acquisition.

### Installation and distribution

- Pin the ESPHome container, ESP-IDF dependencies and upstream eBUS transport.
  Use encrypted API and native OTA with the same per-device key.
- Provide ESPHome packages for Standard and Standard + Developer, alongside a
  Standard-only Aquanext Web installer for the ESP32-C6 Stick.
- Add isolated public firmware builds, versioned USB/OTA manifests, buildable
  source archives and dependency notices.
- Add GitHub Actions for native tests, package validation, public firmware builds
  and tag-gated Pages publication with empty-cache public-package checks.

Compatibility evidence and remaining qualification limits are maintained in
[research](research/topics/aquanext/README.md#qualification-summary).
[Remaining work](TODO.md) includes Web installation hardware checks and energy
subcounter attribution; this release does not claim those checks are complete.
