# Aquanext remaining hot water

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../docs/entities.md).

## Remaining hot-water availability

This remains the principal unsolved user-facing feature: usable hot water, remaining
thermal energy, or remaining showers, rather than lifetime electrical consumption.

### Menu 33 and local read limits

The [BridgeNet HPWH addendum](https://www.manualslib.fr/manual/743010/Ariston-Thermo-Bus-Bridgenet.html?page=5)
lists 33.7.1 (estimated available showers) and 33.7.3 (remaining heating time)
for a remote controller with software 07.04.07. It supplies neither wire IDs
nor calculation rules. The owner reports a binary shower icon; the
[Aquanext manual, PDF p. 21](https://groupe-els.fr/fiches_technique/documentations/chaffoteaux/aquanext-split-inverter-notice.pdf#page=21)
distinguishes that indication from setpoint-based bars. Neither establishes a
numeric shower count on this installation. Menu order does not determine wire IDs.

[Menu/Par gateway research](https://github.com/TheoLeCalvar/ariston-gateway-local-control/blob/main/docs/05-menu-parameters.md)
uses menu-coded strings, but `T_33.7.1` and `T_33.7.3` remain inferred, untested
identifiers without a wire mapping. [Expert Control Link](https://chaffoteaux.fr/gamme/expert-control-link/)
lists Aquanext Link compatibility, not confirmed menu access on the owner's model.

The [Velis owner comparison, post 89](https://www.elektroda.com/rtvforum/topic4148462-60.html#21980166)
reports that proposed field `d946` stayed zero while the display showed one to
three showers. Local `d946`/`5e47` reads returned no Aquanext value; see the
[negative-read record](measurements.md#negative-results-and-deferred-cross-device-leads).
Neither lead establishes shower count or remaining heating time.

### FransO register inventory

[FransO's Nuos Split inventory, post 279, 10 May 2025](https://community.home-assistant.io/t/ariston-group-integration-via-ebusd/738887/279)
contains 275 responding addresses and raw responses. Published addresses must be
byte-swapped to obtain wire IDs. This is an external-device snapshot, not an
Aquanext register dictionary or a comparative series establishing meanings.

On 18 December 2026, bounded local `2000` reads at `7c` returned values for the
following 27 IDs selected from that inventory. Values below are unsigned bytes
or LE words without assigned units; no gateway write was performed.

| Wire ID | Local value | Wire ID | Local value |
|---|---:|---|---:|
| `c0a0` | 9 | `c1a0` | 4 |
| `c8a0` | 2 | `d0a0` | 7 |
| `d5a0` | 0 | `d6a0` | 4 |
| `d9a0` | 0 | `7d47` | 80 |
| `40a9` | 9 | `42a0` | 324 |
| `43a0` | 10 | `44a0` | 399 |
| `46a0` | 0 | `47a0` | 6 |
| `48a0` | 10 | `4ca0` | 0 |
| `50a0` | 10773 | `6ca0` | 140 |
| `6da0` | 450 | `6ea0` | 461 |
| `74a0` | 0 | `75a0` | 546 |
| `76a0` | 89 | `c7a0` | 1 |
| `c9a0` | 1 | `cba0` | 7 |
| `d4a0` | 0 | | |

Normal acquisition was restored and both research sessions closed. No paired
panel-icon observation was recorded, so these snapshots establish readability
only. Small integer values, register adjacency and differences from another
device do not identify a shower count. No remaining candidate has established
hot-water semantics.

### External evidence reported in the snapshot

- [Ariston Nuos user manual](https://www.manualslib.com/manual/2247540/Ariston-Nuos.html?page=83): a shower is defined as 40 L at 40 °C. [Nuos Split Inverter Wi-Fi manual](https://www.manualslib.fr/manual/1133581/Ariston-Nuos-Split-Inverter-Wi-Fi-150.html?page=36) documents an available-shower indicator. Whether the AquaNext computes the same numeric quantity, and where the calculation runs, remains unknown.
- [Actual Nuos-type API response, issue #487](https://github.com/fustom/ariston-remotethermo-home-assistant-v3/issues/487), August 2026, on a Nuos Plus S2 110 L classified as NuosSplit model 7: `/api/v2/velis/slpPlantData/<GW_ID>` returns water temperature, normal/reduced targets, process target, operating mode, boost, HP state and HEM flags. The example contains no remaining-shower or thermal-reserve field. This is a specific device response, not an exhaustive audit of the API. Earlier library inspection found the NuosSplit model unlike Velis does not declare `avShw`. The `plantSettings` example includes `SlpHeatingRate` but does not demonstrate a remaining-time estimate. Newer [ariston-net-api fork](https://pypi.org/project/ariston-net-api/) supports Nuos Split; no direct mapping to the desired local register has been established.
- [Ariston NET Pro](https://www.ariston.com/fr-fr/services-pour-les-professionnels/tutoring-ariston-net-pro) provides remote professional diagnostics and parameter monitoring; no public authenticated API response containing AquaNext shower count or thermal reserve was found. Access to an authorized compatible installation would be needed to test the professional channel directly.
- [Ariston patent EP3662210B1](https://patents.google.com/patent/EP3662210B1/en) was identified in prior research as a potential thermal-estimation reference. It does not establish the installed AquaNext firmware algorithm.

### Other archived investigation avenues

Prior research identified Android app candidates Aqua Ariston NET
(`com.remotethermo.velis`), Ariston NET (`com.remotethermo.aristonnet`), Expert Service
(`com.aristongroup.expert`) and Quick-Fix (`com.ariston.troubleshooting`). App binaries
and embedded firmware have not been analyzed. Gateway deployment/firmware channels and
service portals may yield identifiers or tables, but no usable firmware image or direct
mapping has been obtained. Earlier JANUS IV hardware and spare-part comparisons
suggested shared Nuos/AquaNext platform components; verify exact product part references
before claiming interoperability. The [Nuos Plus
presentation](https://www.cvbeltrame.it/wp-content/uploads/2020/11/presentazione-nuovo-nuos-plus-wifi.pdf)
retains this external lead; exact part references are not supplied.

Tank instrumentation notes: the two low-reading temperature channels do not necessarily
represent well-separated water layers. Previous parts-list inspection suggested a dual
lower probe and a separate upper probe; the exact spatial sensing and estimation
algorithm are not independently validated. Avoid interpreting `60a0`/`61a0` as tank
average solely from their intermediate values. The candidate lifetime electrical energy
counters cannot directly determine current stored thermal energy.

**Decision:** archive the professional-API/app/firmware leads rather than spend more
time on speculative reverse engineering. Reopen if a concrete menu-to-wire mapping, a
compatible authorized gateway trace, or an actionable external discovery becomes
available. The [local register snapshots](#franso-register-inventory) have not
identified a native value. Thermal modelling is deferred at the owner's request.
An independently derived hot-water estimate, if pursued later,
must be clearly distinguished from a native device value and calibrated against real
draws.
