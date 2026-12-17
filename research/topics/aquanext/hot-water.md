# Aquanext remaining hot water

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../docs/entities.md).

## Remaining hot-water availability

This remains the principal unsolved user-facing feature: usable hot water, remaining
thermal energy, or remaining showers, rather than lifetime electrical consumption.

### External evidence reported in the snapshot

- The official [BridgeNet HPWH addendum, page 5](https://www.manualslib.fr/manual/743010/Ariston-Thermo-Bus-Bridgenet.html?page=5) explicitly lists `33.7.1` (estimated remaining showers) and `33.7.3` (remaining heating time). It also lists internal and required temperatures (`33.8.0`–`33.8.4`), superheat (`33.9.5`), general/HP/heating-source states (`33.10.*`), compressor frequency/fan/valve (`33.11.*`), error history (`33.12.0`). This is strong evidence for the capability in the product family, not proof that the same interface exists on this exact firmware.
- [Ariston Nuos user manual](https://www.manualslib.com/manual/2247540/Ariston-Nuos.html?page=83): a shower is defined as 40 L at 40 °C. [Nuos Split Inverter Wi-Fi manual](https://www.manualslib.fr/manual/1133581/Ariston-Nuos-Split-Inverter-Wi-Fi-150.html?page=36) documents an available-shower indicator. Whether the AquaNext computes the same numeric quantity, and where the calculation runs, remains unknown.
- [Actual Nuos-type API response, issue #487](https://github.com/fustom/ariston-remotethermo-home-assistant-v3/issues/487), August 2026, on a Nuos Plus S2 110 L classified as NuosSplit model 7: `/api/v2/velis/slpPlantData/<GW_ID>` returns water temperature, normal/reduced targets, process target, operating mode, boost, HP state and HEM flags. The example contains no remaining-shower or thermal-reserve field. This is a specific device response, not an exhaustive audit of the API. Earlier library inspection found the NuosSplit model unlike Velis does not declare `avShw`. The `plantSettings` example includes `SlpHeatingRate` but does not demonstrate a remaining-time estimate. Newer [ariston-net-api fork](https://pypi.org/project/ariston-net-api/) supports Nuos Split; no direct mapping to the desired local register has been established.
- [TheoLeCalvar gateway reverse engineering](https://github.com/TheoLeCalvar/ariston-gateway-local-control) demonstrates a gateway `Menu/Par` resource addressing menu-coded parameters. A possible identifier to investigate is `T_33.7.1` (and `T_33.7.3`); neither identifier has been observed or tested on AquaNext. Even a successful gateway query would not by itself reveal the wire register unless correlated with bus traffic.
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
available. Historical correlation of the already acquired temperature candidates is the
low-cost next avenue. An independently derived hot-water estimate, if pursued later,
must be clearly distinguished from a native device value and calibrated against real
draws.
