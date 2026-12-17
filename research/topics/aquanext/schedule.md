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

Future: read native schedule, expose it in HA, then consider writes separately after
qualifying the protocol and complete block semantics. Do not assume a write format from
a passive broadcast.


## Research status

Deferred by the owner on 17 December 2026. Preserve the observed blocks and
qualification boundaries; this is not current implementation work.
