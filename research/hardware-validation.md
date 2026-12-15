# Aquanext hardware validation

This is the consolidated evidence record for stages 1–4 on 15 December 2026.
It describes the tested installation only. Earlier wording is retained in Git
as explained in the [research index](README.md). Deployment procedures belong in
[installation](../docs/installation.md), not this record.

## Tested unit and off-bus installation

- Chaffoteaux Aquanext Split Inverter 270 L with an ebusd Adapter v5 C6 Stick:
  ESP32-C6FH4 revision 0.2, integrated 4 MiB flash.
- Initial USB flash used native macOS esptool 5.7.0 while eBUS was disconnected.
  Secure Boot/Flash Encryption were disabled; no eFuse was changed. The original
  full-flash backup remained SHA-valid and untouched.
- Factory image: 925,936 bytes, SHA-256
  `5c906702c5f3ab8fb6073bdff96accaa20bb29a242283a73a32fac1e6fd0b470`.
  Write verification passed. ROM remained in download mode after USB resets;
  disconnect/reconnect without holding the button allowed application boot.
- Encrypted API and Docker LAN access to API/OTA were verified off bus. Initial
  diagnostics were passive/not busy/not wedged, with no transactions or frames.
  One isolated RX byte was not treated as a telegram. Initial free heap was about
  297 kB, minimum 289,104 bytes, largest block 278,528; this was not a load test.
- Subsequent encrypted OTA worked and retained identity/keys. Historical hostname
  changes are not protocol evidence; current naming is in configuration docs.
  A 25-character base name with MAC suffix was rejected by ESPHome; its limit
  explains the shorter current default. No OTA password or new secret was added.

Stage 1's offline preparation established reproducible configuration/build,
policy tests and replay tools, but made no physical compatibility claim. Earlier
build sizes and routine test totals are historical Git data, not current limits.

## Passive electrical/software checks (stage 2)

Before bus reconnection, the UART driver reported 2400 baud, 8 bits (enum 3), no
parity (0), one stop bit (1), with inverted TX/RX and the official RX14/TX15 mapping.
Five software samples of GPIO15 read low, as expected for this interface's UART
idle configuration. Only pad input observation was enabled; UART output routing
was unchanged. No analog voltage, startup transient or isolated eBUS-side waveform
was measured. The official pin table is not a full electrical schematic.

The off-bus capture had no TX event, transaction, response, CRC or overflow event.
No concrete incompatibility was found that required a transport modification.
The user then reconnected eBUS for a short passive check.

## Passive reception (stage 2)

Private source: captures/raw/stage2-connected-01.jsonl, 45 seconds; hash in the
[capture provenance table](captures/README.md). The disconnected source is
captures/raw/stage2-disconnected.jsonl. Detailed analysis stays privately in
`.esphome/stage2-analysis.json`.

- 1,599 UART bytes in 54 RX blocks, no TX block; 11 hub frames, all replayed
  CRC-valid with identical addresses, command and data. Two `a9 01` escapes
  correctly became logical `aa`. No unfinished tail.
- 69 firmware events, consecutive sequences 334–402, one boot, no gap. Collector
  close was the only disconnect. Four stats snapshots stayed passive, not busy
  or wedged; transaction/failure/arbitration/CRC/overflow counts were zero.
- Free heap was 295,988 bytes throughout; minimum 285,988, largest block 278,528.
- Window counters showed RX +1,078 and frames +7 while in-window UART blocks
  totalled 1,074 bytes. Non-atomic block/counter boundaries explain why a four-byte
  window difference cannot establish physical loss or completeness.
- All messages were `77` → `fe`, `2010`: nine legacy `d69a` composite matches
  (initial CSV SIN field 1, BCD mode 0/off) and two `da46` observations. Unused
  bytes remained raw. Stage 4 later decomposed the composite structurally;
  see [protocol research](protocol.md#aquanext-semantics-and-original-contract).

No unicast reply, temperature, setpoint, clock or holiday coverage was established
by this window. No crash, visible heap drift or instrumented loss was found;
no endurance or silent-physical-loss claim follows.

## Authorized active reads (stage 3)

Private sources: captures/raw/stage3-baseline-01.jsonl and
captures/raw/stage3-active-01.jsonl; analysis in `.esphome/stage3-analysis.json`.
The baseline lasted 20 seconds, observed source `77` to `fe` and no source `31`,
with zero TX/CRC/arbitration/overflow counters. This did not prove that no silent
peer could use `31`; the observed-address conflict veto remained enabled.

During this experiment only, temporary OTA enablement allowed a 40-second session.
Encrypted API verified identity, followed by six seconds of observation before
arming. One request at a time, at least five seconds between starts:

| Request | Observation and reference interpretation |
|---|---|
| `2000` → `7c`, ID `6313`, request ID 3001 | Synchronous reply begins `01`; signed LE value /10 = 20.2 °C, the reference's upper tank temperature. Master/reply CRC and target/initiator ACKs valid. Admission to result: 68 ms. |
| `2001` → `fe`, ID `6126`, request ID 3002 | Broadcast sent, then `200e` from `77` to `fe`: 55.0 °C, limits 40.0–70.0 °C, signed LE /10. One matching candidate. |

The deferred frame was decoded 63 ms after `broadcast_sent`, or 58 ms after the
final TX SYN by software timing. Starts were 6,294 ms apart. No competing
`2001/6126` request was observed and only one answer matched, a strong experimental
association without inventing a broadcast transaction ID.

No independent temperature measurement or sensor-position/calibration check was
performed. The received maximum 70 °C is an observation, not a universal bound;
the original HA normal setpoint allows 75 °C. The reference was not altered.

Both transactions succeeded: zero failures, arbitration losses or CRC errors.
There was one source-`31` TX start per request, no observed retry; upstream echo
and handshake handling remained unchanged, with final SYN captured. Configured
arbitration delay was 200 microseconds, not an electrical timing measurement.
No collision was deliberately induced.

Eleven valid RX telegrams were replayed: two own transactions and nine foreign
frames. The nine passive callbacks exactly matched the foreign replay frames;
the own unicast reply matched its active result. Six foreign frames occurred
during the session and two after close, with one earlier foreign frame in the
full capture. A passive-response count of zero does not contradict the active
reply delivered through its own callback.

The capture had 99 consecutive events (sequences 15–113), seven experiment actions,
no overflow, sequence gap or reset. Free heap stabilized at 295,804 bytes, minimum
285,812 and largest block 270,336. This short result establishes no long-term bound.
Session close left passive/not busy/not wedged state. The read lock was restored
and redeployed through encrypted OTA; a session-open request was then rejected,
with no transaction or TX during closure verification. No other register was read.

## Decoder validation (stage 4)

Cross-source offline replay evidence is owned by
[protocol research](protocol.md#cross-source-decoder-replay). No new active read
was performed for stage 4. Encrypted OTA deployed the decoder with the read lock
unchanged; encrypted API confirmed the existing name and MAC identity afterward.
Version remained 0.1.0; the upstream transport was unchanged.

Private source: captures/raw/stage4-passive-01.jsonl, 45 seconds; analyses in
`.esphome/stage4-live-analysis.json` and `.esphome/stage4-final-validation.json`.

- 74 consecutive firmware events, one boot, no TX event or sequence gap.
- Thirteen frame callbacks; all embedded structural results matched Python,
  including explicit unsupported-command handling.
- Twelve complete raw telegrams were CRC-valid: eleven `2010` and one unsolicited
  `203b`. These exactly matched the first twelve callbacks. `203b` was observed
  only, never sent.
- The final callback immediately preceded collector close, before the final UART
  chunk was exported: only eight of fourteen required wire bytes were available.
  It is a boundary fragment, not a thirteenth complete raw replay match. Its
  callback result matches Python, but full raw equivalence cannot be claimed.
- Replay was corrected to expose pending bytes as fragments at disconnect/gap/
  connection boundary/reboot instead of silently clearing them. The minimal
  [boundary excerpt](captures/README.md) preserves the truncation.
- Five snapshots stayed passive, not busy or wedged. Successes, failures,
  arbitration losses, CRC errors and dropped events were zero.
- Free heap: 294,508 then 294,500 bytes; minimum 286,532; largest block 270,336
  throughout. Maximum captured JSON record: 351 bytes. No reset or drift beyond
  the initial eight-byte change was observed in this short window.

Fresh passive validation covers observed `2010` structures. Other supported
layouts use historical Aquanext/Nimbus replay and synthetic tests as documented
in protocol research. This is not a universal device, electrical timing,
lossless-capture or endurance claim. No HA entity migration, write or new register
search was performed.

## Passive cache validation (stage 5)

A 23-second off-session capture on the same unit checked the new cache through
the encrypted API, with reads/writes disabled and no configured polls. Identity
was checked before requesting only cache/statistics snapshots. Private source:
`captures/raw/stage5-passive-01.jsonl`, SHA-256
`961990fc157ec9af8e4cd0db3920eca06ee9214e190c15af9baedbfeec118084`.
The tested OTA image SHA-256 was
`e888483af9abeb29b746a6bd6b7bb1769cab9583dc644f526c81be9ff407fd0f`;
this validates the passive cache path, not later active scheduling refinements.

Six complete `2010` telegrams replayed successfully; fresh cache entries for
`d69a`, `c29a` and `6147` matched their received bytes. There were 42 consecutive
firmware events, one boot, no gap, no TX and no reported queue/CRC/arbitration
error. Snapshots stayed passive, not busy or wedged. Free heap snapshots were
288,952 / 288,944 / 287,344 bytes, minimum 279,956; largest block 270,336 throughout.
These few samples are not a memory-stability assessment.

No active cadence, grouped-read compatibility or write acceptance was tested.
All real write families, especially clock/holiday encoding and confirmation,
remain hardware-unverified and require explicit authorization before transmission.
Existing protocol excerpts already represent these broadcast structures; no
additional duplicate capture is published.

The final scheduling revision was also deployed with the same default locks and
an empty poll list. Encrypted API identity and passive/not-busy/not-wedged
statistics were checked after reboot; no active session was opened. The earlier
capture above remains evidence for the passive cache path only.
