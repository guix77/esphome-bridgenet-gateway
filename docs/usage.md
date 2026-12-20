# Daily use and troubleshooting

## Home Assistant

Add the gateway using the ESPHome integration and the API encryption key supplied
at installation. **BridgeNet gateway** owns connectivity and protocol diagnostics;
**Aquanext** is the equipment sub-device linked through `relation: via`.

Standard provides temperatures, operating states, user controls and installer
read-only diagnostics. Use Boost, Heating mode and Schedule mode for ordinary
operation; the configuration section holds setpoints and the other controls.
The [entity catalogue](entities.md) lists names, ranges and enablement defaults.

Configured acquisition starts after boot and continues without an HA connection.
HA retains the last valid equipment values when observations are missing or
invalid; a visible value alone does not establish freshness. Entities are unknown
before their first valid observation or comparison. See
[publication behavior](entities.md#acquisition-freshness-and-publication).

## Holidays

1. Prepare the complete date and time in **Holiday end**. These edits are local.
2. Press **Program holidays** once to send that prepared value.
3. Follow **Holidays active** and **Actual holiday end** for equipment state.
4. Press **Stop holidays** to stop the holiday period explicitly.

The prepared date remains editable and is separate from the observed end date.
After sending, the display can temporarily show the requested result while waiting
for confirmation, then return to the last observed state if confirmation expires.
Do not automatically repeat an uncertain command. The exact preparation,
confirmation and rollback rules are in [entities](entities.md#business-entities-aquanext).

## Clock

**Clock out of sync** reports clock drift or a persistent absence of device time.
It and **Device clock** are disabled by default in Standard; enable them in HA
if you want the diagnostic or observed timestamp.
**Sync clock** controls automatic correction and restores your chosen state.
Reading the clock or enabling its diagnostic does not write it.
See [clock behavior](entities.md#clock-diagnostics-and-synchronization) and
[timezone configuration](configuration.md#timezone-and-calendar-conversions).

`bridgenet_aquanext` logs accepted clock correction requests.
`bridgenet.control` logs command admission,
transmission and results independently of the verbose `bn` traffic log.

## Troubleshooting

- Cannot connect: check DHCP/IP, the API key and TCP 6053. OTA uses TCP 3232;
  verify that separately. `host.docker.internal` is not the gateway address.
- An entity is disabled: enable it in the HA entity registry. Package defaults
  apply to initial registration; existing registry choices remain in effect.
- Values stay unchanged: check gateway connectivity, CRC errors, failed
  transactions, Passive mode, Transport wedged and Address conflict. Retained
  values do not prove that recent bus communication succeeded.
- A command is rejected or unconfirmed: consult its result logs and the
  [control policy](entities.md#control-exposure-policy). Transport success alone
  does not establish adoption; do not retry an uncertain write automatically.
- Detailed bus investigation: install the [Developer extension](developer.md).
  Its authorization gates must not be bypassed to clear a transport problem.

## Developer tools

Bus investigation and offline analysis require the following reference sections
in the explicit Developer guide. Existing section links are retained here.

<a id="passive-capture-and-offline-analysis"></a>
- [Passive capture and offline analysis](developer.md#passive-capture-and-offline-analysis)

<a id="normal-acquisition-and-authorized-research-reads"></a>
- [Normal acquisition and authorized research reads](developer.md#normal-acquisition-and-authorized-research-reads)

<a id="typed-writes"></a>
- [Typed research writes](developer.md#typed-writes)

<a id="generic-research-transactions"></a>
- [Generic research transactions](developer.md#generic-research-transactions)

<a id="diagnostics-and-limits"></a>
- [Research diagnostics and limits](developer.md#diagnostics-and-limits)

<a id="passive-device-clock-observation"></a>
- [Passive device clock observation](developer.md#passive-device-clock-observation)
