# Aquanext acquisition and publication

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../docs/entities.md).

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
At this read-only checkpoint, all real write families, especially clock/holiday
encoding and confirmation, remained hardware-unverified and require explicit authorization before transmission.
Existing protocol excerpts already represent these broadcast structures; no
additional duplicate capture is published.

The final scheduling revision was also deployed with the same default locks and
an empty poll list. Encrypted API identity and passive/not-busy/not-wedged
statistics were checked after reboot; no active session was opened. The earlier
capture above remains evidence for the passive cache path only.

## Active acquisition validation (stage 5)

The owner authorized reads of known registers only. Two bounded sessions tested
the standard YAML acquisition profile and a separate two-register grouping profile.
No register write or write session was requested. Source captures remain private
and retain all UART blocks, frames, events and timestamps at exported resolution:

| Capture | SHA-256 |
|---|---|
| `captures/raw/stage5-standard-01.jsonl` | `8afaf1071f0bd3a845932a6d98a347e3fa5dad4b79c073b6ba2009ef31bca570` |
| `captures/raw/stage5-group-01.jsonl` | `2efc7015aa0d837dc5a74dd6ef742fcd66fd8291fafca6aaac045ca525dc74c0` |

The standard observation lasted about 150 seconds after arming (180-second
permission budget); the grouping observation about 78 seconds (110-second budget).
Both sessions drained pending transport before explicit close. Final OTA restored
the standard YAML profile with reads/writes locked and grouping disabled. Encrypted
API identity, passive statistics and rejection of an arm request were verified.

### Standard profile and coexistence

All 22 known readable IDs were acquired: 16 synchronous and six deferred-register
families. The capture replay has 75 complete valid telegrams, including 19 own
`2000` and six own `2001` transactions. All 25 transactions succeeded. Two explicit
requests (701/702) shared one physical read; request 703 returned `cached` without
sending. There were 902 consecutive firmware events, one boot and no export gap,
CRC error, transaction failure, arbitration loss or reported queue overflow.
Synchronous admission/result software delays ranged from 91 to 125 ms.
Minimum spacing between application starts was 5,000 ms; it was not reduced.

Temperature repeats were observed, but the full cold-start backlog delays the
nominal 60-second target: two refrigerant registers repeated after 75,156 ms and
`6313` after 130,465 ms following an explicit initial read. The configured queue
deadline is now 180 seconds so this initial work is not discarded at the former
30-second application deadline. This is not a claim that every temperature arrives
within 60 seconds during startup. Steady-state cadence remains to be characterized.
Five-minute user and hourly installer intervals were configured, not observed
through a complete cycle; installer startup reads were observed.

Snapshot ages of 1 ms versus 60 seconds produced stale/fresh distinctions while
retaining last values. Broadcast heating-state/target data updated passively and
were never polled. Valid deferred broadcasts refreshed the common cache. The
capture did not establish an unsolicited broadcast period sufficient to suppress
all user-parameter polling; do not claim that frequency qualification is complete.
No Home Assistant publication or research downsampling was introduced.

One final raw fragment corresponds to a callback at the capture boundary: 51
foreign callbacks versus 50 complete foreign replay telegrams. No sequence loss
was reported, but complete raw equivalence is not claimed for that final fragment.

### Grouped `2000` and arbitration

A request containing `6413` and `6313` returned a full mask and two valid values.
The selected wire evidence is in [capture provenance](../../captures/README.md#stage-5-grouped-read-comparison).
Both grouped values were 28.6 °C by the reference scaling. Subsequent individual
reads gave `6313` = 28.6 °C, `6413` = 28.8 °C and later `6313` = 28.7 °C. These
non-simultaneous samples support coherent decoding, not strict temporal equality,
sensor independence or physical calibration. The near-identical temperature
research remains deferred until parity.

The group capture contains 29 valid telegrams (four own `2000` transactions) and
one two-byte noise item. All four transactions succeeded; there was one reported
arbitration loss, zero CRC errors, zero final failures and no export gap or drop.
There were 281 firmware events and one boot. Synchronous delays ranged from
67 to 5,105 ms; the longer delay includes the arbitration/retry path. No collision
was deliberately provoked. The transport remained unchanged. This validates the
two-ID pair only, not eight-ID batches, mixed profile groups or partial masks.

## Continuous normal acquisition

The owner authorized retaining the standard acquisition profile in normal
operation, with durable read/write capabilities and separate bounded research
and write windows. A single OTA enabled this policy. No poll tuple, interval,
freshness setting, queue deadline, transaction spacing, grouping configuration,
transport revision, entity identity or version changed. Component defaults remain
passive; gateway.yaml explicitly enables continuous acquisition. Both authorization
windows start closed. Current behavior is described in
[configuration](../../../docs/configuration.md#acquisition-and-authorization).

Simulated component lifecycle tests verify automatic reads beyond 300 seconds
without renewal; rejection of explicit research reads and writes without their
windows; expiry alongside an in-flight/shared normal poll; write confirmation
while normal polling is configured; pause/drain/resume with the existing spacing;
and persistent address-conflict/transport-deadline vetoes. These software tests do
not establish hardware coexistence of parameter writes and continuous polling.

Two successive API observations on one hardware boot verified normal acquisition
without opening a research session during the initial observation. The first
and last initial-observation snapshots were 214.411 seconds apart, with the own
transaction counter increasing from 3 to 37 and both windows closed. The observer
then disconnected; the second connection found normal acquisition still running.
The greater-than-300-second boundary is covered by the simulated test, not claimed
from this shorter hardware observation.

The second observation opened an empty two-second research session. Its expiry
left normal acquisition running with both windows closed. Closing the already
closed write window also preserved normal reads. Explicit `session 0` reached
passive/idle state; the counter remained 38 during a ten-second passive capture,
with no gateway UART TX. `resume` restored normal reads, increasing the counter to
39 without arming either window. Normal acquisition was left running; no further
OTA or session renewal was needed.

All 39 own transactions since boot succeeded, with zero final failures, CRC
errors, arbitration losses, dropped events or export gaps. The two captures retain
36 complete own requests, all allowlisted `2000`/`2001` reads; the initial snapshot
already counted three transactions before attachment. Replay has 125 complete
CRC-valid telegrams and one boundary fragment, so full raw equivalence across
attachments is not claimed. No write intent, write-window opening or own parameter
write was observed.

Seven temperature registers had later request-start intervals of 60.099–60.114
seconds after initial intervals around 75.15 seconds. The dome register had only
its initial repeated interval in this window. These are software admission
timings; they do not prove physical sample timing or uniform cadence under all
loads. Five-minute user-parameter repetition and hourly installer repetition were
not observed here. Existing startup/mixed-load qualifications remain in force.

Private full-resolution sources:

| Source | SHA-256 |
|---|---|
| `captures/raw/continuous-acquisition-01.jsonl` | `55402f2e94980b55ed9c2b0022190c742817246dabd61eaa3a91c6e9db622fab` |
| `captures/raw/continuous-acquisition-controls-01.jsonl` | `dad808e1eb2858c29b235031810d21c3010c897788ab2a91b9c32fa7c09147c5` |

See [lifecycle excerpts](../../captures/README.md#continuous-acquisition-lifecycle).

## Continuous acquisition deadline correction

Source inspection of the pinned transport
[`05f3c961`](https://github.com/CommunityFirmware/esphome-ebus/blob/05f3c9617dd7267bcb0e83d292aa50e46b3e964c/esphome/components/ebus/ebus.cpp)
establishes that `send_request()` queues work, arbitration loss retains that work
for up to three retries, and every retry obeys the configured rate ceiling.
Waiting in IDLE for bus access has no total transaction deadline. Consequently,
the gateway's ten-second application deadline can expire during legitimate
five-second-spaced retries. Its former permanent veto set listen-only mode,
preventing queued work or arbitration retries from reaching their callback.
This establishes a software path to stopped continuous acquisition; it does not
identify the cause of the owner's recent 35 °C dome reading or link it to API
log-client saturation. A transport-deadline stop was independently recorded in
the earlier [P32 capture](measurements.md#p32-passive-ihm-trial-17-december-2026).

The correction lets an admitted normal read drain through its callback without
admitting another transaction. It leaves the transport revision, polling strategy,
spacing, temperature publication and research/write authorization unchanged.
Post-correction observations and their limits are recorded in the
[long-log observation](#long-log-acquisition-observation-2130-december-2026).
An absent callback still holds the one transaction slot; no cancellation or forced
transport reset is claimed. Current lifecycle behavior is specified in
[architecture](../../../docs/architecture.md#acquisition-and-typed-commands).

## Long-log acquisition observation (21–30 December 2026)

Source: owner-supplied private `bridgenet-20261221-203709.log.gz`, compressed-file
SHA-256 `8f7428481b35671f3301cb65ff040fec8f7be541d9ea0ed425f897f8d906ce2a`.
The 737,595-line ESPHome text log spans 21 December 20:37 to 30 December 20:43.
Dates between explicit host date markers are reconstructed from midnight rollovers;
times below are collector wall times, not electrical measurements. The owner
confirmed being away with Holidays enabled. No new device access was performed
and no capture excerpt is published.

An OTA/reboot occurs on 22 December at 10:37. Both boot banners say 0.1.2;
compilation changes from 20 December 16:38:19 UTC to 22 December 09:28:01 UTC.
The later diagnostic line numbers and behavior are consistent with the fixes
subsequently committed in [`a6b73ad`](https://github.com/guix77/esphome-bridgenet-gateway/commit/a6b73ade9338f258eca65338ec6da45d9106abbb),
before its version bump, but the log contains no firmware/source hash to establish
exact identity. The [deadline correction](#continuous-acquisition-deadline-correction)
describes the failure path and changed behavior.

Before OTA, 50,607 consecutive BN events contain 8,638 started reads and 8,638
successful read completions. All 5,036 statistics snapshots report normal
acquisition enabled, neither session open and no wedge; the last transport
counters have zero failures/CRC errors/drops and seven arbitration losses.
Each outdoor/refrigerant register returns one unchanged numeric value across
698 or 699 synchronous replies, while tank readings vary. These fixed values
therefore occur in device responses, not just retained API publications.
Temperature request intervals have medians around 70.2 seconds and maxima up to
150.4 seconds under this full Developer profile; a 60-second publication period
does not establish an identical acquisition period.

After OTA, BN events are absent, so callback timing and per-request recovery
cannot be reconstructed. Published tank values continue changing through the
end of the log, including after the failed-transaction counter first reaches
one on 28 December at 20:47. The final diagnostics retain zero CRC errors and
capture drops, 311 arbitration losses and one failed transaction. There is no
further boot banner. Reported free heap ends at 270,020 bytes and its minimum
stabilizes at 232,256 bytes on 22 December. This supports sustained acquisition
without an observed permanent stop after correction; it does not prove that a
particular admitted read exceeded its former deadline and subsequently drained.
The owner accepted this observation as sufficient and does not require a separate
contention/recovery trial; the unobserved callback path remains an evidence limit.

Holidays becomes ON on 25 December at 00:08 and OFF on 30 December at 11:03,
with a 16 °C target during that interval. Dome temperature progressively falls
from about 45 °C to 29.3 °C before reheating; upper/lower readings also vary.
Outdoor and refrigerant readings remain fixed during the intervening idle days
and vary again during the final heating cycle. This is compatible with retained
idle equipment measurements, not evidence of a gateway-wide acquisition stop.
API warnings persist after OTA (41 full-buffer and 49 unresponsive-log-client
warnings), with one common approximately four-minute observation gap on
23 December. Zero capture-drop diagnostics do not establish lossless delivery
to the log client, and no causal link between these warnings and a bus stall is
demonstrated.

## Read-only native API publication (stage 6)

The read-only publisher was deployed with the existing default read/write locks,
grouping disabled and the acquisition profile unchanged. No session was armed and
no equipment query or write was sent. The encrypted API advertised the main
BridgeNet Gateway plus Aquanext with relation `via`: 19 original read-only
business entities and ten gateway diagnostics. No number/select/switch/button or
provisional mirror of a future control was listed.

A 72-second API/log observation retained 21 complete raw telegrams and 21 frame
callbacks, no TX or export gap, and zero transaction/CRC/arbitration/drop counters.
The current target sensor's two regular reports were 60.005640 s apart while raw
frames continued between them. The initial subscription snapshot is not counted
as a periodic publication. Current heating mode produced one initial state and
no duplicate reports during this window. These observations do not test every
possible discrete transition; those paths also have simulated-transport coverage.
The upper tank temperature was missing/unknown under the read lock, not zero or
a stale synthetic value. The unobserved holiday state also remained missing.

Source and minimal API reports: [capture provenance](../../captures/README.md#read-only-api-publication).

The owner subsequently confirmed both devices and their `via` relationship by
manual inspection in Home Assistant. This does not qualify every entity state or
transition. Clock correction evidence is recorded separately above; holiday and
error paths remain unqualified.
API metadata, device information and detailed reports remain private under
`.esphome/stage6-*.json`. This validates native API declarations and observed
publication; the device registry display has the separate owner confirmation above.
The gateway was not found by name in the connected HA device search before OTA;
no HA integration/config entry was created or modified by this task.


## Remaining targeted checks

Characterize full-profile cold-start latency rather than repeating the initial
two-register trial. The [long log](#long-log-acquisition-observation-2130-december-2026)
now characterizes later cadence under the observed Developer load, without
establishing a cold-start bound. Grouping beyond the recorded pairs remains
unqualified; the later
[52d8/53d8 trial](measurements.md#bounded-grouped-d8-read-17-december-2026)
qualifies that specific D8 response. Complete HA checks of installer
entity ownership/defaults, retained and initially unknown values, and Clock out
of sync; reuse the already recorded P6/P12 startup/API observation. These checks
are distinct from unexplored protocol error paths, which remain research questions.

## Owner observation of initial Developer population (17 December 2026)

The owner observed the experimental HA entities populate progressively, including
`unknown_6ba0` followed later by D8 pairs, and finally confirmed that all were
populated. This is owner-reported HA evidence of initial population, not a timed
capture, a measured startup bound or qualification of hourly repetition. The
initial unknown states therefore did not establish a persistent acquisition
failure. The separate [bounded 52d8/53d8 read](measurements.md#bounded-grouped-d8-read-17-december-2026)
qualifies that pair's response independently. Counter meanings remain open.
