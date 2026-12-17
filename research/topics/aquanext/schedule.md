# Aquanext weekly schedule

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../docs/entities.md).

## Weekly schedule

Passive `2051` captures match the configured daily normal-temperature window
11:00–20:00.

- First byte: `0x0d` or `0x1d` where `d` is the hexadecimal day index 0–6 (notation, not a literal fixed byte); high nibble selects the half-day.
- Second byte: `07`, observed constant; meaning unresolved.
- Next 12 bytes: 24 half-hour nibbles, `0` reduced and `5` normal in the observed schedule.
- Morning payload: `000000000000000000000055` (normal 11:00–12:00).
- Afternoon payload: `555555555555555500000000` (normal 12:00–20:00).
- All seven morning indices and five afternoon indices appeared in valid captures. Afternoon `13` and `15` were not seen. Do not infer that missing blocks are empty or that all seven days were independently captured.
- The physical UI supports a common daily schedule and individual daily schedules. Storage/broadcast behavior across these modes and the day-name mapping remain to be verified.

The `2050` frames remain a candidate for related configuration. Previous community work
on Nuos Plus described the same half-hour representation; see the [BridgeNet community
thread](https://community.home-assistant.io/t/ariston-group-integration-via-ebusd/738887).
The snapshot reports an independent local match; the exact community encoding post is
not identified in the existing repository references, so attribution remains unresolved.

The [read-only HA text sensor](../../../docs/entities.md#weekly-schedule) now
implements passive display. Production editing is deferred pending a suitable
native ESPHome Schedule component; the bounded write trial below is separate
from an implemented scheduling API.


## Research status

Reopened by the owner on 17 December 2026 for the IHM correlation below.
Passive weekly text readout is implemented, without new hardware deployment. An explicit schedule query and the
meaning of `2050` are still unidentified. The bounded morning-block write trial
below provides limited write evidence; it does not identify a dedicated All days
command or qualify every slot/afternoon pattern.

## IHM and bus correlation (17 December 2026)

The owner reported U2.1 All days, then U2.2 Sunday through U2.8 Saturday
(displayed SAT--DAY), with a common 11:00–20:00 program. The editor offers four
START/END pairs; unused pairs are left at 00:00 and final OK saves the program.
These are owner IHM observations, not proof that a prefilled edit is already saved.

During a five-minute passive API/log observation, the owner saved Sunday at
11:30–20:00, then Saturday at 11:30–20:00, leaving other pairs unused. Sunday
changed the `2051` morning block with day index 0; Saturday changed day index 6.
The afternoon blocks remained consistent with noon–20:00. Endpoint day mapping
is directly correlated; Monday–Friday indices 1–5 follow the IHM order and the
observed sequential blocks, without separate edits of each intermediate day.

The changed morning half-hour identifies low-nibble-first time ordering within
each byte: the low nibble represents the earlier half-hour. Earlier whole-hour
boundaries had not distinguished nibble order. With 11:30 as the start, only the
last morning half-hour is normal. The high nibble of the first payload byte
selects morning (0) or afternoon (1); the second byte remains 07 with unknown
meaning. All 14 distinct day/half-day blocks were received.

The owner then saved All days 11:00–20:00. Later Sunday and Saturday morning
blocks both returned to 11:00, and the latest full set of 14 blocks matched
11:00–20:00 for every day. This demonstrates that saving All days replaced the
tested individual-day times on this installation, without establishing internal
storage layout or an independent common/individual mode flag. Original operation
was restored; no heating-demand experiment was needed.

No gateway schedule query, parameter write, scan/reset or research/write session
was used. The observer requested local statistics only; normal acquisition
continued. These are CRC-valid firmware callbacks, not raw UART replay; the
logger was INFO and raw UART capture remained disabled. Exact installed source
revision was not independently recorded. Private source:
`captures/raw/schedule-ihm-20261217T084307Z.private.jsonl`, SHA-256
`310a4e2cce08ba58029b9ea2806f7faa417b9a476c4cccea44d7d36e9c974339`.
No export sequence gap was recorded. No capture excerpt is published.

## Bounded morning-block writes and restoration (17 December 2026)

The owner explicitly authorized all days 11:30–20:00 followed by restoration to
11:00–20:00. Two bounded batches each sent one `31` → `fe` `2051` message per
morning day index 0–6, keeping the captured 14-byte layout and second byte 07.
Only the earlier half-hour nibble of the final morning byte was changed; all
unchanged afternoon blocks were left untouched. All seven sends in each batch
completed at transport level, without automatic resend.

The owner consulted Sunday and Saturday through the IHM editor without changing
values or performing final OK, and confirmed 11:30–20:00 for both. After the
restoration batch, the owner confirmed the return to 11:00–20:00. Those two days
therefore have independent owner IHM adoption/restoration evidence, rather than
only send completion or outgoing echoes. Intermediate days were sent but not
individually inspected. This was seven day-specific updates, not an identified
wire command corresponding to the IHM's All days shortcut.

Research/read and write windows were bounded to 120 and 90 seconds respectively
for each batch, explicitly closed afterward, and normal acquisition restored.
Both final snapshots showed closed windows, no wedge, zero failed transactions
and zero CRC errors. No scan/reset, firmware build, OTA, temperature or operating
mode write was performed. Multi-slot schedules and afternoon changes remain
untested; the owner accepted the read-layout interpretation without requiring
separate tests of each of the four IHM slots. No production schedule writer is
implemented by this trial.

Private log sources (no raw UART capture or published excerpt):

- `captures/raw/schedule-write-trial-20261217T085110Z.private.jsonl`, SHA-256
  `7f659596004cb7dee2b2fd1574b4766e3345c86c278a9932d28d8159c98a0a13`.
- `captures/raw/schedule-write-restore-20261217T085347Z.private.jsonl`, SHA-256
  `efc6a420ffdd5fb88b0ec34832284a7c956743ffa53feaa2df00cee2af9bc385`.
