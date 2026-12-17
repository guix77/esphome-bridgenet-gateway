# Research

- [Protocol](protocol.md): framing/decoder evidence, transport limitations,
  Aquanext-specific questions and negative or unverified results.
- [Hardware validation](hardware-validation.md): the tested unit, off-bus checks,
  passive reception, active-read/write experiments and publication checks. The
  [owner IHM inventory](hardware-validation.md#owner-ihm-inventory) records menu
  observations, heater software versions and register-mapping confidence.
- [Active error research](topics/error/README.md): no active-error read request
  identified; no-fault indication and `2004` event semantics remain open.
- [Capture excerpts](captures/README.md): minimal reproducible public evidence.

These are evidence records, not deployment instructions. Use [docs](../docs/README.md)
for current operation and [TODO](../TODO.md) for remaining implementation work.

## Validated functions and experimental findings

Implemented entities and controls are described in the
[entity reference](../docs/entities.md); qualification on the single tested
Aquanext installation is in the [hardware qualification summary](hardware-validation.md#qualification-summary).
A protocol observation or external-device report is not an implemented feature.

| Area | Evidence and current status |
|---|---|
| Existing acquisition, temperatures and controls | Implemented; per-path qualification and limits are indexed in the [hardware record](hardware-validation.md#qualification-summary). |
| [Native electrical energy](protocol.md#native-lifetime-energy-candidates) | Exact additive counter identity observed; strong U7.1 numerical match. Standard publishes U7.1 and two neutral diagnostic subcounters using the strongly supported scale. [Initial paired reads and API publication](hardware-validation.md#standard-da-energy-acquisition-after-ota) are observed. Differential calibration, source assignment and reset behavior remain open. |
| [Weekly schedule](protocol.md#weekly-schedule) | Passive half-hour encoding matches the configured window. Day names, missing blocks and mode metadata remain unresolved. No native schedule readout/editor yet; existing schedule-mode control is separate. |
| [Stored error history](protocol.md#error-history-p30) | Three raw identifiers correlate with IHM codes; date correlation in one record. [One Standard diagnostic](../docs/entities.md#error-history) now aggregates startup reads; time fields and descriptive labels remain future work; active `2004` errors are separate. |
| [Board identity](protocol.md#firmware-identification), [P6/P12 and temperature candidates](protocol.md#installer-parameters-and-temperature-candidates) | Numerical/version matches and raw reads recorded; P6/P12 and main-board version are implemented as read-only diagnostics. Differential validation and remaining candidate sensor semantics are still open. |
| [AF/D8 registers](protocol.md#other-cumulativevariable-registers) | Raw values observed; meanings, units, monotonicity and pairing remain candidates. [Developer instrumentation](../docs/developer.md#experimental-aquanext-measurements) is implemented; hardware qualification remains open. |
| [Cross-device negative results](protocol.md#negative-results-and-deferred-cross-device-leads) | Explicit unavailable responses and missing replies retained with test conditions; no blanket claim of support or absence. |
| [Remaining hot water](protocol.md#remaining-hot-water-availability) | No native shower-count, remaining-time or stored-heat mapping established on this firmware. External API/app/firmware leads are archived pending concrete evidence. |

Use the [implementation and validation backlog](../TODO.md#research-implementation-and-qualification)
for next steps. None of these research proposals authorizes device transactions.

## December 2026 consolidation

The owner-supplied `bridgenet-research-2026-12-16.md` snapshot is consolidated
into the existing protocol record, hardware inventory and TODO, rather than
published as a second specification. Input SHA-256:
`6e3552d2df3d65f89b0038059525188f89363e1b448bec09e908c0c45089bf9b`.
Raw response bytes, schedule payloads, source links, negative results and deferred
avenues are retained in the linked protocol sections. The original input remains
unchanged; no full private capture, binary or identifying API example is added.
The snapshot supplies decoded bytes rather than capture provenance hashes for
these additional reads. Its reported observations are not independently replayed
or revalidated here, and are not new reproducible wire fixtures.

Evidence terms: **observed** means local capture/owner evidence as attributed;
**strong match** means corroborated interpretation still needing differential
validation; **candidate** means unconfirmed semantics; **unavailable** means an
explicit no-value response, never a numeric zero. External sources and earlier
app/library/parts inspections are retained as reported by the snapshot; URLs,
source contents and mutable revisions were not rechecked during consolidation.
Exact legacy schedule-post attribution and exact part references remain missing.

Reconciliation preserves the earlier D9 energy failures alongside the later DA
match; it does not turn the candidate 10 kJ scale into a calibrated energy sensor.
The `63a0` dome match is a single-sample correlation, while sensor position and
cloud equivalence remain unknown. P29's 5 °C inventory value and the later 3.4 °C
reading are not simultaneous. The P22/P23 numbering remains open; a later
[owner heating observation](hardware-validation.md#p25p26-owner-ihm-and-ha-correlation-16-december-2026)
supports the existing P25/P26 assignments without confirming P29’s register. The extra history response is not a displayed tenth slot,
and its identifier is distinct from active-error encoding. Earlier clock claims
are qualified by the later successful API/automatic-sync confirmation trials.
Holiday optimism is already implemented; its remaining hardware checks and the
broader optimistic-control improvement stay separate in TODO.

## Consolidation provenance

This research consolidates the initial audit, findings, installation and stage
1–4 reports previously under docs/. Their original wording, historical plans,
routine build/test results and machine-specific context remain recoverable from
commit `a17ac76`, for example:

```sh
git show a17ac76:docs/audit-2026-12-14.md
git show a17ac76:docs/stage3.md
```

The consolidated English text preserves observed numbers and limitations while
removing superseded plans and duplicate operational instructions. Original CSV,
HA templates, hex, identifiers and private captures are not translated or edited.
No new hardware experiment was performed for this reorganization.

## Sources

| Source | Inspected revision / evidence | Use |
|---|---|---|
| [CommunityFirmware/esphome-ebus](https://github.com/CommunityFirmware/esphome-ebus) | `05f3c9617dd7267bcb0e83d292aa50e46b3e964c` | Unmodified transport; framing and callback inspection |
| [koszoaron/ebusd-ariston-nimbus](https://github.com/koszoaron/ebusd-ariston-nimbus) | `52e54c7a52411048d5a8c6ab6e3935a4fa179159` | Framing/register decoder adaptations, public historical fixtures and external device observations |
| [ysard/ebusd_configuration_chaffoteaux_bridgenet](https://github.com/ysard/ebusd_configuration_chaffoteaux_bridgenet) | `48a335b821d93f58d31709c80bf22ac30d5df53b` | BridgeNet command research and historical context |
| [Ariston eBUS community thread, page 21](https://community.home-assistant.io/t/ariston-group-integration-via-ebusd/738887?page=21) | Owner messages 419/420, 6 May 2026, as recorded in the initial audit | Aquanext `63a0` and holidays observations |
| [Official Stick documentation](https://adapter.ebusd.eu/v5-c6/stick.en) | Inspected during the initial audit | Pin mapping; not a full electrical schematic |
| [Supplied local reference](../reference/README.md) | Original ebusd/HA files | Aquanext functional contract |

The documentation organization and development principles were inspired by
[guix77/esphome-aldes-usb-gateway](https://github.com/guix77/esphome-aldes-usb-gateway),
particularly its [agent guidelines](https://github.com/guix77/esphome-aldes-usb-gateway/blob/main/AGENTS.md)
(inspected file blob `e35c1f4b004beccbbc298dee7bd78ca06fb0d4c0`). No Aldes device
protocol, firmware implementation or compatibility claims are imported.
For reused source licences and redistribution obligations, see
[THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).
