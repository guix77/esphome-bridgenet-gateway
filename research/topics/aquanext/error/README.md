# Aquanext active errors and stored history

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../../docs/entities.md).

## Error history (P30)

`2002`, destination `7c`, payloads `04 00` through `04 09`. These were sent as bounded,
explicitly authorized research transactions because the existing API classifies the
command as potentially modifying. No changes were observed; sessions were closed and
normal acquisition restored.

| Payload | Raw response | Local display correlation |
|---|---|---|
| `04 00` | `ff 00 a1 01 1a 0c 08 01 0e 00 1a` | Slot 9, 046, 2026-12-08 |
| `04 01` | `ff 00 b2 01 ff ff ff ff ff 00 1a` | Slot 8, 053 |
| `04 02`–`04 08` | `ff 00 af 01 ff ff ff ff ff 00 1a` | Slots 7–1, 334 |
| `04 09` | `ff 00 a1 01 ff ff ff ff ff 00 1a` | Extra record, not shown in the previously inspected UI slots |

The repeated sequence of seven 334 faults is compelling evidence for the record ordering
and code mapping. Raw bytes 3–4 (one-based positions) map `a1 01` → 046, `b2 01` → 053,
`af 01` → 334 on this installation. Treat the two bytes as raw identifiers; uint16 LE
(417, 434, 431) is a convenient representation, not proof of the complete field
encoding. External boiler tables use different mappings, so the AquaNext dictionary must
be model-specific. Bytes 5–7 (one-based) in the first record (`1a 0c 08`) match
year/month/day = 2026-12-08. Time encoding, flags, zone, trailing bytes, missing dates
and the semantics of the extra slot remain open. `04 09` is not identical to `04 00`
because it lacks the date.

Sources: [ysard's Mira C Green ebusd
CSV](https://github.com/ysard/ebusd_configuration_chaffoteaux_bridgenet/blob/master/mira_c_green.csv),
[wrongisthenewright's BridgeNet
CSV](https://github.com/wrongisthenewright/ebusd-configuration-ariston-bridgenet/blob/main/ariston.csv).
These are cross-device references, not authoritative AquaNext error dictionaries. No
fault descriptions are published here; verify any future labels against the exact
product manual.

The [Standard history diagnostic](../../../../docs/entities.md#error-history) now implements
one startup acquisition and one aggregate field with raw identifier fallback and
valid observed dates. Time decoding and descriptive labels remain unimplemented
until qualified. Keep current/active error
handling (`2004`) separate from stored history; no-fault representation and mapping of
spontaneous events are not yet established. The [active-error research](#active-error-indication-and-no-fault-state)
tracks these questions separately; no active-error read request is identified.
No need to provoke faults.

### Home Assistant reception confirmed (17 December 2026)

The owner confirmed that Error history appeared in Home Assistant and accepted
closing its startup-acquisition task. This is owner-reported reception of the
implemented diagnostic; no new capture or code/date comparison was supplied.
Active-error semantics and the unresolved historical fields above remain separate.

## Active error indication and no-fault state

Status: open research, without an identified active-error read request.
Active-error consultation is not ready implementation work. Stored P30 history is a separate,
[implemented diagnostic](../../../../docs/entities.md#error-history).

## Local evidence

On 17 December 2026, the owner reported that the Aquanext IHM displayed no
problem. This is an owner observation, not an independently read bus status.

An offline search examined 82 private JSONL captures under `captures/raw/`,
89 local JSONL/log files under `.esphome/` (excluding build/dependency directories)
and the five published JSONL excerpts under `research/captures/`. The search
checked decoded command fields and replayed raw UART RX with the existing
`bridgenet_cli.capture.Replay` parser. Neither path found a `2004` telegram;
recorded API states also supplied no usable Error code value. Captures and logs
can overlap; these counts do not represent independent observation windows or
continuous coverage. Originals remain private and unchanged; no new capture
excerpt is published.

The [supplied Aquanext CSV](../../../../reference/ebusd/config/aquanext.csv)
declares Error code as a received `2004` broadcast, not an explicit read.
The current [entity behavior](../../../../docs/entities.md#business-entities-aquanext)
retains its first byte as a raw decimal value, with no qualified Aquanext error
labels or no-fault indication. No register, destination/payload combination or
other concrete request for reading the active fault has been identified.
The known `2002 / 04 xx` queries read historical records and do not establish
whether a fault is active now.

### Repeated local `2004` announcements (21–22 December 2026)

The [owner's long log](../acquisition.md#long-log-acquisition-observation-2130-december-2026)
supersedes the earlier lack of local `2004` observations. Before the 22 December
OTA, it contains 560 firmware callbacks marked CRC-valid, from `77` to `fe`:
fourteen repetitions of the same ordered set of forty six-byte payloads, roughly
hourly (first-to-first intervals 3613.796–3613.918 seconds). Each set takes about
five seconds. These are frame callbacks; the text
log contains no UART wire bytes for independent CRC/framing replay.

The first three bytes are always 255, 0, 0; bytes four/five contain forty
different little-endian identifiers, and the final byte is always 124 (`7c`).
Those identifiers include the three raw identifiers independently correlated
with stored P30 codes 046, 053 and 334. Every identifier's payload remains
unchanged across the fourteen repetitions. This is compatible with a repeated
error/status catalogue or snapshot, but does not establish that all forty faults
are active, that they appeared/resolved during each sequence, or that the initial
255 means healthy. Active state, byte roles and initialization semantics remain
unqualified; no fault was provoked or independently checked at the IHM.

The current first-byte publisher ignores 255, explaining the absence of an
Error code state despite these callbacks. Substituting historical labels or
publishing forty active faults would be unsupported. The useful new evidence is
local periodic multi-identifier traffic; the next semantic observation needs an
independent device fault/status correlation, without provoking a fault.

## External lead and its limits

The community [BridgeNet error-protocol research](https://github.com/ysard/ebusd_configuration_chaffoteaux_bridgenet#protocol-for-the-errors),
reviewed on 17 December 2026, describes `2004` appearance/disappearance events
on other equipment, with information beyond the first code byte. This suggests
an event-based state model, potentially without periodic healthy-state broadcasts.
It is a hypothesis for Aquanext, not a concrete read lead or a qualified decoder.
A first-byte-only display could be insufficient to distinguish an active fault
from its resolution if Aquanext uses that model.

### FransO Nuos Split report supplied by the owner

The owner supplied a forum quotation attributed to
[FransO](https://community.home-assistant.io/u/franso), describing an Ariston
Nuos Split stopped by displayed error 335, reportedly a main-board/security-board
communication fault. The author restored operation by cycling power and explicitly
did not capture the active fault on eBUS. The original post permalink/date were
not supplied and the forum post was not independently retrieved; the quotation
is external-device owner-supplied evidence, not an Aquanext trial.

The supplied `2002 / 04 00` response has an eleven-byte body with the same
leading bytes and raw identifier position as local P30 records. Its identifier
is `b0 01` (LE `0x01b0`), correlated by the author with 335. This extends the
external dictionary alongside the locally qualified `af 01` → 334; it does not
qualify 335 on Aquanext or establish a general arithmetic conversion to display
codes. In the quoted response, candidate year/month/day/hour/minute bytes decode
to 17 December 2026 at 10:55, whereas the prose says 18 December. The time fields
are a useful lead, but this date mismatch remains unresolved. The listing omits
slot `04 01`; no missing record is reconstructed.

The author also reports periodic `2004` broadcasts beginning with `ff 00` every
hour and twenty seconds after recovery. This corroborates periodic Nuos/Aquanext
error-related announcements, without establishing identical cadence or fields.
Locally, `0x01b0` appears once in each of the fourteen forty-identifier sets,
alongside the known P30 identifiers. Its presence alone therefore cannot identify
an active 335. A per-identifier status snapshot/catalogue remains a plausible
model, but the roles of the initial `ff 00 00`, active/cleared state and final
`7c` remain unqualified. The quoted history identifies a past error; it contains
no `2004` transition captured during that error and supplies no healthy-state
decoder. The boiler event model above must not be transferred unchanged.

## Open questions

- Is there a non-modifying request or register for the current fault state? None
  is currently identified; whether one exists remains unknown.
- Does Aquanext emit `2004` on fault appearance and resolution, and which fields
  distinguish those events? Is there any explicit healthy-state indication?
- Which raw identifiers and labels apply to Aquanext active errors? Historical
  P30 identifiers and inherited Hybrid/Nimbus labels do not establish this.
- How could state be initialized reliably after a gateway reboot or missed event?

Resume from a documented non-modifying query or a naturally occurring, correlated
IHM/bus observation. Silence and a hypothetical zero byte are not evidence of
"no fault". No fault was provoked and no device or bus request was made for this
investigation. Keep this question here until concrete evidence supports an
implementation task.
