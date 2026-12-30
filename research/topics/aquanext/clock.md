# Aquanext clock

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../docs/entities.md).

## Sunday clock correction (20 December 2026)

On the owner's Aquanext, owner-supplied logs showed automatic `2070` requests
accepted, sent and unconfirmed while device broadcasts retained 18 December.
The target payload `0f11140c071a` encoded Sunday 20 December at 17:15 with
weekday 7, following the original CSV's generic date encoding. Earlier successful
writes had used Tuesday and Wednesday, so they did not validate Sunday.

Two separately owner-authorized trials used installed Developer actions on
owner-flashed 0.1.1 based on `3dac32c` with diagnostic logging. In each trial,
Sync clock was temporarily OFF, research and write sessions were each bounded
to 60 seconds, and exactly one explicit write was requested. A same-date Friday
correction from 14:58 to 15:08 was adopted: HA reported the matching timestamp at
host `2026-12-20T16:29:51.799007Z`, then observed progression to 15:09. The second
trial requested Sunday 20 December 17:32 with raw payload `2011140c001a`, using
weekday 0. The owner confirmed the correct date and current time on the IHM,
which displays the day of month, not the weekday. HA retained its earlier Friday
value because the installed decoder rejected weekday 0. No wire capture or
firmware completion result was collected for these trials.

Both trials ended with session closure and acquisition resume requested; HA
confirmed Sync clock restored ON and passive mode OFF. These observations support
Sunday 0 on this installation, without establishing a general date-advancement
restriction or a need for a seventh write byte. The corrected encoder uses
Sunday 0, Monday 1 through Saturday 6. Publication, drift comparison, clock-presence
tracking and the CLI now accept Sunday 0; legacy Sunday 7 remains decodable.
The original supplied CSV is unchanged. The later
[long-log observation](#long-log-timezone-observation-2130-december-2026)
qualifies publication on a Sunday and automatic corrections on other weekdays;
it does not contain a Sunday automatic write.

## Long-log timezone observation (21–30 December 2026)

Source, reboot boundary and firmware-identity limits are recorded in the
[acquisition observation](acquisition.md#long-log-acquisition-observation-2130-december-2026).
Before OTA, matching device calendar fields alternate between UTC publication
with zero offset and Paris winter conversion with a one-hour offset. Five
automatic corrections are accepted, sent and confirmed; send-to-confirm delays
are 89–120 ms in firmware uptime. Requested local hours alternate correspondingly,
with reported drifts around minus/plus one hour. This establishes changing
calendar conversion rules rather than five rejected clock writes. It does not
identify the API client responsible for changing those rules.

The explicit equipment timezone, CLI `provide_time=False` and admission-time
clock regeneration in [`a6b73ad`](https://github.com/guix77/esphome-bridgenet-gateway/commit/a6b73ade9338f258eca65338ec6da45d9106abbb)
address that software path. After OTA, one correction at 10:38 is confirmed and
Clock out of sync becomes OFF at 10:39. No subsequent clock correction or ON
transition appears through 30 December. After this initial correction, published
UTC time trails the collector's local wall clock by one hour plus roughly
18–68 seconds, consistent with Paris winter time and minute-resolution device
announcements. Sunday 27 December continues to publish valid timestamps.
This qualifies observed stability over the supplied log, without a recorded HA
restart or a physical DST transition. The owner accepted this observation as
sufficient and does not require a separate HA-restart trial.

The same log publishes an active holiday end of 30 December 10:00Z and records
Holidays becoming OFF around 11:03 local that day. These timestamps are mutually
consistent with Paris winter conversion; no new IHM verification or exact
equipment expiration latency is established.

## Clock broadcast history

Offline inspection after reduced-setpoint validation covered all eleven local
Aquanext JSONL captures and the two pinned Nimbus historical logs. This did not
re-run firmware tests or contact equipment. The full per-source report and hashes
are private in `.esphome/clock-history-analysis.json`.

### Aquanext

The eleven captures span 621.815 seconds in total across separate connections,
including 5.055 seconds off bus; they contain 267 complete CRC-valid telegrams.
There are zero `2070` telegrams in UART replay and zero matching firmware frame
callbacks, during passive observations, read sessions and the normal/reduced
setpoint trials. No export gap marker is present, but known boundary fragments
and physical-capture limits still apply. The sum is not a continuous ten-minute
observation and cannot establish a minimum period or absence of broadcasts.

No spontaneous clock cadence or trigger was established in these early captures. The
reference `b,dhw,clock,...fe,2070` defines passive decoding, not a way to request
the clock. No active clock query is documented in that reference. A menu action,
boot event or rare period could be relevant, but these remain untested questions;
no such action or scan is inferred or performed.

### Nimbus (external evidence)

| Public source | Observed span | Clock messages | Inter-arrival min / median / max |
|---|---|---|---|
| `heat_request_20261007.log` | 239.895 s | 12 | 19.186 / 19.956 / 20.644 s |
| `idle_heat_long1.log` | 453.034 s | 23 | 19.143 / 20.002 / 20.447 s |

All 35 are CRC-valid, from master `70` to broadcast `fe`, with seven payload
bytes. All decode to valid calendar fields using VTM + HDA, preserving the extra
byte. No clock telegram includes an ebusd transmit segment. The heat-request
fixture is documented upstream as spanning a setpoint change that starts the
compressor; regular broadcasts occur before and after that transition. The idle
fixture also contains regular broadcasts. This is consistent with periodic clock
announcements by that installation's Sensys; no observed clock request or heating
transition is required to explain them. It does not prove absence of all possible
triggers, and is not evidence that Aquanext broadcasts every twenty seconds.
Minimal original wire excerpts and timestamps are in
[capture provenance](../../captures/README.md#nimbus-clock-cadence-external-device-evidence).

### Implications for clock setting

Do not invent an active clock query from a broadcast definition. An outgoing
`2070` echo or successful send cannot confirm adoption. The initial
[authorized trial](#clock-write-validation) obtained matching
broadcasts after the confirmation timeout. Later [API and automatic-sync trials](#api-and-automatic-clock-confirmation-16-december-2026)
reached firmware `confirmed` with matching independent broadcasts and owner IHM
checks. The [corrected-publication observation](#corrected-publication-and-standard-acquisition)
also measured roughly twenty-second passive clock intervals on this installation;
this supersedes the earlier lack of local cadence evidence, without establishing
a universal or boot-time period. The current default-off synchronization control
and its freshness rules are described in [entities](../../../docs/entities.md#control-exposure-policy).
The local CSV's six-byte VTM + HDA encoder must not gain Nimbus's seventh byte
without Aquanext-specific evidence.
## Clock write validation

The owner reported an active programmed heating window and authorized exactly one
`2070` write with the current Europe/Paris local time. At host
`2026-12-15T11:33:03.156174+01:00`, the typed encoder requested 11:33 on
15 December 2026 (Tuesday), using six VTM + HDA bytes. Temporary firmware had an
empty poll list; read/write sessions were bounded to 90 seconds. No equipment
read, other write or application resend was performed.

Raw RX replay contains exactly one own CRC-valid `31` → `fe` telegram:
`31fe207006210b0f0c021a86`. The transport reported one successful transaction,
zero failures, CRC errors, arbitration losses or dropped events. The 136-record
capture contains 25 complete CRC-valid telegrams and no export gaps.

Firmware returned `unconfirmed` after its existing 30-second confirmation timeout.
Subsequent independent `77` → `fe` broadcasts at host 11:33:33.771306 and
11:33:34.248771 both report the requested date, weekday and 11:33. Their seventh
bytes are respectively `0c` and `00`; these are preserved without inferred meaning.
This establishes matching device-reported clock fields after the six-byte write,
not long-term clock progression, timezone semantics or automatic-sync readiness.
The owner subsequently confirmed that the heater IHM displayed the correct date
and time. Together with the matching broadcasts, this validates this single clock
correction. That trial's firmware result was `unconfirmed`; no confirmation behavior
was changed during that trial.

Both sessions were explicitly closed before restoring the standard locked
firmware, including the requested `BridgeNet gateway` friendly name. The technical
name and entity declarations were unchanged. A subsequent encrypted API observation
verified the renamed device, passive/idle transport and zero active transactions
after reboot. Private full-resolution source:
`captures/raw/stage5-clock-write-01.jsonl`, SHA-256
`58cc6fc791ef8fb585efe67dc524f93d77b16b0a6fd91e3eb0bb037b62836c0b`.
See [minimal wire provenance](../../captures/README.md#clock-write).

### API and automatic clock confirmation (16 December 2026)

On the Aquanext, firmware `8e52e1a` (version 0.1.0) was tested with normal
acquisition running. The owner authorized a ten-minute clock offset through the
advanced API, followed by automatic restoration after enabling `Sync clock` in
Home Assistant. No firmware change, rebuild or OTA was needed for these trials.

| Path | Device-local time before → requested/adopted | Firmware result | `sent` → `confirmed` |
| --- | --- | --- | --- |
| Advanced `research_write_clock`, Sync clock OFF | 09:00 → 09:10 | `confirmed` | 119 ms |
| Automatic `sync_clock()`, owner enabled Sync clock in HA | 09:12 → 09:02 | `confirmed` | 119 ms |

Both trials were on 16 December 2026, Wednesday, with Home Assistant's dynamic
Europe/Paris winter rules. Each private capture replays exactly one own CRC-valid
`31` → `fe` `2070` write: payload `0a09100c031a` for the offset and
`0209100c031a` for restoration. Each was followed by an independent CRC-valid
`77` → `fe` broadcast with the same six calendar bytes and an extra `0c` byte.
The firmware emitted `accepted`, `sent`, then `confirmed`; the native automatic
path uses `control_result` for admission and `write_result` for completion.
The delays above come from firmware millisecond counters, not host log-delivery
times or physical electrical measurements.

The current `AquanextProfile::confirms()` requires source `77`, destination `fe`,
the matching command and an exact match of the six requested calendar bytes;
it accepts the device's extra trailing byte. The successful send alone did not
confirm either operation. The earlier unconfirmed trial above is not reproduced
with this firmware, so no confirmation criterion or timeout was changed.

For the advanced write, the API observer first verified Sync clock OFF and a
fresh passive clock. Research and write sessions were bounded to 120 and 90
seconds, respectively, and explicitly closed after the result; normal acquisition
was resumed. The owner confirmed the +10-minute state on the heater IHM, then
enabled Sync clock in HA. The automatic observer opened neither authorization
window and sent no equipment command. At the next scheduled check, the existing
synchronization policy restored the clock. The published Device clock returned
to `2026-12-16T08:02:00Z`, and the owner confirmed the restored time on the IHM.
Sync clock was left ON as selected by the owner.

Final diagnostics showed normal acquisition active, both research/write windows
closed, no wedged transport, zero failed transactions, CRC errors or dropped
events. Both captures have no export gap. This qualifies confirmation of these
two `2070` paths under the observed conditions; it does not qualify `2071`, DST
transition hardware behavior or every clock error path. Minimal evidence and
private source hashes are in [capture provenance](../../captures/README.md#clock-confirmation).

### Clock publication diagnosis

After the locked OTA, Home Assistant reported `Device clock` as `unknown` since
2026-12-15 10:34:18 UTC. The gateway reboot changed its recorded boot ID, and
the clock observation slot is RAM-only. A reboot therefore clears the previous
clock observation. Its configured 120-second freshness limit would also expire
an observation without a subsequent broadcast; neither condition invalidates the
successful correction of the heater's own clock.

A later 32-second passive API/log observation received 12 frame callbacks,
including a CRC-valid `77` → `fe` `2070` with payload `330b0f0c021a00`:
2026-12-15 11:51, Tuesday, trailing byte `00`. Despite this fresh valid clock
frame, the native API only reported `missing_state=true`, with no subsequent
valid clock state. HA's timestamp metadata was correct. Transport remained
passive/idle with zero own transactions, zero UART TX events and no export gaps.
Thus absence of a new broadcast does not explain the persistent unknown state.

The publication conversion mixes libc `mktime()` with ESPHome's embedded
`localtime_r()` override. In the pinned ESPHome version, generated configuration
calls `time::set_global_tz()` with the parsed Europe/Paris timezone, without
configuring libc's `TZ`. The two conversions therefore use different timezone
state; the date round-trip fails and `local_timestamp()` returns an empty value,
which clears the entity. Holiday-end timestamps use the same conversion.

An offline host reproduction using the pinned generated ESPHome
`time/posix_tz.cpp`, its embedded `localtime_r()` override and the generated Paris
timezone reproduces the empty timestamp. The earlier host publication tests set
libc `TZ` and used libc for both conversions, so they missed this mismatch. The
same captured clock fields publish correctly under that host-only configuration.
This isolates a publication defect rather than failed heater clock adoption.
No firmware fix or OTA was applied during this investigation. Correction must
use the parsed ESPHome timezone consistently and preserve DST gap/ambiguity checks.

Private source: `captures/raw/clock-publication-passive-01.jsonl`, SHA-256
`9195c2c05fd02fde3864e77c8b43767e93c9bf0f4fcc7dd85649e5d92b240bc0`;
detailed API metadata and analysis remain in
`.esphome/clock-publication-passive-analysis.json`.
No session was armed and no bus query or write was sent.

### Corrected publication and standard acquisition

The owner prioritized completion of read-only publication before further writes.
The integrated firmware fixes timestamp conversion using ESPHome's parsed
timezone for both candidate offsets and round-trip calendar validation. Tests
linking the pinned embedded timezone implementation cover winter/summer offsets,
DST gaps and repeated hours, invalid dates and the observed seven-byte clock
payloads, with libc left in UTC. These are software checks, not hardware evidence
for unobserved active holiday dates.

HA publication now retains the last valid value independently of operational
freshness, including after invalid observations or read failures. Each valid
passive clock observation publishes immediately, including repeated timestamps.
Readable mode labels are applied only at publication; entity identities are
unchanged. See the [architecture rule](../../../docs/architecture.md#last-valid-publication-versus-operational-freshness).

One bounded hardware session reused the exact standard YAML acquisition profile
and 150-second active observation from stage 5. Poll tuples, intervals, passive
preference, five-second minimum spacing, queue policy and disabled grouping were
unchanged. Only read capability was temporarily enabled; writes remained locked
and no write session was opened. Passive boot was observed for 32 seconds before
arming a 180-second read session, explicitly closed after the observation and
transport drain. This was a publication check of the existing profile, not a
discovery or grouping experiment.

All 22 allowlisted registers were acquired. Fourteen temperature API values
matched their cached signed-tenths values within float precision. The API retained
the same 19 business and ten gateway entity identities. Sixteen business states
were populated: the fourteen temperatures, the readable current mode and the
clock. Error, holiday-active and holiday-end data were not observed in that window.

All 25 own transactions succeeded: 19 `2000` and six `2001` reads, with no other
own command, write intent or write-session event. Replay retained 98 complete
CRC-valid telegrams; firmware reported zero transaction failures, CRC errors,
arbitration losses, dropped events or export gaps. The final transport state was
passive, idle and not wedged. Cache entries older than acquisition `max_age`
remained marked stale internally while valid temperature publications remained
available. Acquisition startup timing remains qualified by the existing stage 5
record; this trial does not change or guarantee all nominal intervals.

Ten passive `77` → `fe` `2070` broadcasts each produced a matching UTC native API
timestamp, including repeated clock fields. The initial subscription snapshot is
excluded. Observed inter-arrival times were 19.079–20.204 seconds (median 20.075)
over roughly three minutes. This establishes that cadence for this installation
and window after the clock correction, not a universal or boot-time guarantee.
The former 120-second entity expiration would span about six observed periods,
but it is removed under the last-valid-publication rule; no acquisition or
automatic-decision freshness threshold is inferred from this short observation.

Private source: `captures/raw/stage6-reads-01.jsonl`, SHA-256
`c088f8b684b714d44c37c5ea0322c38deeb3a1e7d0b0fd6b98d4dc76c7f929b4`.
See [clock publication excerpts](../../captures/README.md#corrected-passive-clock-publication).
The default locked source configuration was restored after the session.

A later passive subscription on the same gateway boot found all 14 temperature
API values still matching their last valid cached samples. Thirteen samples were
about 4.36–4.38 hours old; the passive current target remained recently observed.
All 22 acquisition-profile cache entries were stale at the diagnostic 60-second
threshold, while their published values remained available. The own transaction
count was still 25, with passive/idle transport and no new UART TX. This was an
observation of naturally elapsed time, not an additional acquisition session or
an endurance prerequisite. Source: private
`captures/raw/stage6-retained-passive-01.jsonl`, SHA-256
`2cfdf2cca1483f595347111f099bca84ba8f36d7636549cee2d84215c0a75ab2`.
The native API now reported Holidays active false with Holiday end missing; the
triggering holiday frame was outside the retained windows, so no additional
holiday payload fixture or active-date hardware validation is claimed.

The owner manually confirmed all 14 temperature/thermal-parameter entities as
available and coherent, the readable `Off` mode, the correct Device clock changing
each minute, and Holidays active `Off`. Error code and Holiday end remained
unknown. Repeated clock broadcasts can publish the same minute timestamp; the
owner's minute-level display observation is consistent with the raw/API record.
No complete hardware qualification of the unobserved error or active-holiday-date
paths is claimed. The final encrypted OTA restored both default configuration
locks after these owner checks. A minimal post-OTA API check verified the expected
device, passive/idle transport and zero active transactions on the new boot.
No acquisition session was reopened. Gateway reboot clears the RAM-only observed
values; subsequent passive observations repopulate them normally.

### API timezone authority

In ESPHome 2026.11.0, `APIConnection::complete_authentication_()` requests time
from every authenticated client. With dynamic timezone support enabled,
`on_get_time_response()` replaces the global calendar rules whenever a response
contains `parsed_timezone`; it does not identify HA as a privileged source.
The pinned aioesphomeapi 46.25.1 supplies time by default and detects its client's
local timezone. The project's CLI previously retained that default, whereas the
ESPHome log client explicitly sets `provide_time=False`. These source paths
establish competing timezone providers as a possible cause of UTC/local rule
replacement, without identifying which client supplied the rules during the
owner's incident. The payload `1607160c021a00` represents 07:22 local; UTC and
Paris winter rules yield 07:22Z and 06:22Z respectively.

The standard package now uses the explicit
[equipment timezone](../../../docs/configuration.md#timezone-and-calendar-conversions),
and the CLI disables time provision. Queued automatic corrections are rechecked
against live time before transport admission. Active holiday dates share the
calendar conversion, but no automatic holiday rewrite is established by this
incident. Post-correction observations and their limits are recorded in the
[long-log observation](#long-log-timezone-observation-2130-december-2026).
