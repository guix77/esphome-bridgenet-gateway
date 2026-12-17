# Aquanext holidays

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../docs/entities.md).

## Holiday write validation

Holidays `2071` were initially inactive by the gateway entity and owner IHM
confirmation. Exactly two commands were sent: activation until 2026-12-16 11:00
in device-local time (`03 00 0b 10 0c 1a 00`), then Stop Holidays
(`00 ff ff ff ff ff ff`). The owner confirmed ON after activation and OFF after
Stop Holidays, restoring the initial state. The return date was not consultable
on the IHM after setting, so its adoption was not independently verified.
Both operations ended firmware `unconfirmed`, as automatic confirmation is not
implemented. The write window was closed and continuous acquisition remained active.

### Holiday end read publication (15 December 2026)

With the standard profile running, an authorized typed `2071` write requested
18 December 2026 at 14:37 device-local time, flag `0`. The Aquanext subsequently
broadcast `03 25 0e 12 0c 1a 00` from `77` to `fe` (CRC-valid). The native API
published `2026-12-18T13:37:00Z`, Holidays active true; the owner confirmed
18 December at 14:37 and active holidays in HA. The earlier IHM activation
validation above was reused, not repeated. The write ended `unconfirmed`;
this independent observation does not add firmware automatic confirmation.

One typed stop was then sent. Publication initially retained the prior date;
a later Aquanext `2071` broadcast contained `00 00 00 00 00 00 00`,
without establishing exclusive causality for the stop command.
The owner next selected three holiday days on the IHM, which displayed no return
hour. Its CRC-valid `77` → `fe` broadcast was `03 3b 17 11 0c 1a 00`:
17 December 2026 at 23:59 device-local time. The native API reported
`2026-12-17T22:59:00Z` and Holidays active true; the owner confirmed
17 December at 23:59 and active holidays in HA. This records the observed
result of the IHM selection, not an assumed three-times-24-hour duration.
A final typed stop was sent once; the heater subsequently broadcast
`00 ff ff ff ff ff ff`. The native API then reported Holidays active false and
Holiday end missing (`missing_state=true`), restoring inactive holidays.
All three typed commands ended `unconfirmed`; none was resent. The bounded
read/write sessions were closed and normal acquisition restored after each
command. No acquisition interval, allowlist or transport setting changed.
Minimal frame events and private-source hashes are retained in the
[capture provenance](../../captures/README.md#aquanext-holiday-end-publication).

### Native HA holiday confirmation (16 December 2026)

The owner programmed Holiday end in HA for 29 December 2026 at 00:00
device-local time. The CET's CRC-valid `77` → `fe` broadcast matched the date;
firmware request 1879048193 reached `confirmed` 25.117 seconds after `sent`.
HA published the matching end date and Holidays active ON.

The owner reported selecting the date first, then setting 18:30 separately,
and using Stop holidays. The requested 18:30 was not observed on the bus or in
the published state. Subsequent native requests 1879048194–1879048196 each
reached `sent`, then `unconfirmed` after 30 seconds. Offline decoding of UART TX
and CRC-valid RX echoes identifies all three as `31` → `fe` stop commands with
`00 ff ff ff ff ff ff`; no 18:30 activation was emitted in this initial window.
No subsequent CET
`2071` broadcast was observed, including at least 42 seconds after the last send.
HA still reported active holidays at the state check after the second stop. The IHM was unavailable for verification, so adoption of the
time edit and stop remains unknown; neither is qualified. The observer sent no
writes, opened no research sessions and changed no firmware or acquisition
settings. Normal acquisition remained enabled with both research sessions closed.

At the owner's request, one subsequent advanced typed write explicitly requested
29 December 2026 at 18:30 device-local time. Request 548652336 reached `sent`,
but no matching CET broadcast was observed. It ended `unconfirmed` when the
bounded write window expired 27.737 seconds after `sent`, before the full
30-second confirmation deadline. HA reported Holidays active OFF and no end
date; adoption of 18:30 is not established. No retry was sent. Final diagnostics
showed normal acquisition enabled and both research sessions closed.

### Post-OTA native HA holiday trial (16 December 2026)

After deploying the 120-second confirmation/coalescing changes, the owner set
29 December in HA, then separately selected 18:30 and 18:35. Only the midnight
request reached the native control handler and was emitted (CRC-valid UART RX
echo); no accepted or rejected time-edit request was logged. It ended
`unconfirmed` at 120.005 seconds. The CET subsequently broadcast the matching
midnight date at 138.440 seconds after `sent`, establishing adoption after the
confirmation deadline; HA also displayed 00:00. The owner's subsequent Stop
holidays command was emitted with the established stop payload and also ended
`unconfirmed` at 120.005 seconds. No CET stop broadcast was observed through at
least 158 seconds after sending; HA still reported active holidays at the final
state check, so stop adoption remains unknown. Normal acquisition continued,
both research sessions stayed closed and no observer parameter writes were sent.
The successive HA time edits and stop confirmation remain unqualified.

### Local holiday preparation and explicit programming (16 December 2026)

After the preparation-only OTA, the owner edited Holiday end to 29 December
2026, then 18:00 and 18:30. Each edit was immediately published locally; no
gateway bus write occurred during preparation. Program holidays emitted exactly
one `31` → `fe` `2071` command with the complete 18:30 date. Its CRC-valid UART
echo matched the request. Firmware returned `unconfirmed` at 120.003 seconds;
the CET broadcast the exact date at 214.129 seconds after `sent`. HA then showed
Holidays active ON and Actual holiday end matching the prepared date. This
qualifies local preparation, explicit emission, adoption and observed publication,
but not internal confirmation within the unchanged 120-second window.

The owner's subsequent Stop holidays emitted the existing stop payload once,
with a CRC-valid UART echo, and ended `unconfirmed` at 120.009 seconds. The owner
verified holidays stopped on the IHM without changing it. The CET also broadcast
`00 ff ff ff ff ff ff` at 269.531 seconds after `sent`; HA showed Holidays active
OFF and Actual holiday end missing, while retaining the prepared 18:30 date.
Stop adoption is therefore established by both CET and IHM evidence. The two
post-command returns followed the roughly five-minute spacing already observed
before programming; neither arrived within the confirmation deadline. No observer
parameter writes or research-session openings were performed. Normal acquisition
remained enabled. Payloads, confirmation deadlines and version 0.1.0 were unchanged.

## Owner acceptance (17 December 2026)

The owner closed the holiday qualification task based on the already observed
IHM adoption of programming and stop. The firmware confirmation timeout in those
trials did not establish command failure. This acceptance adds no new trial or
measurement of the current 360-second window; the dated observations above retain
their original outcomes and limitations. No further holiday trial is requested.
