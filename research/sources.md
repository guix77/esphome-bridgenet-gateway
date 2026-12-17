# Research sources and consolidation provenance

Shared source revisions, attribution and provenance. Device-specific sources
and interpretation limits remain with their research topics.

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
[owner heating observation](topics/aquanext/measurements.md#p25p26-owner-ihm-and-ha-correlation-16-december-2026)
supports the existing P25/P26 assignments. The [17 December follow-up](topics/aquanext/measurements.md#owner-ihmha-comparisons-17-december-2026)
rules out a direct P29/`68a0` match and retains calculated superheat as a hypothesis.
The extra history response is not a displayed tenth slot,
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
