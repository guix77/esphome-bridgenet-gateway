# BridgeNet protocol evidence

Common framing, structural decoding and transport findings. Device-specific
semantics and experiments are indexed under [Aquanext](topics/aquanext/README.md).
Evidence from one installation or external product is not universal BridgeNet
compatibility. Source revisions are retained in [sources](sources.md).

## Framing and transport decision

The initial 14 December 2026 audit inspected all upstream eBUS schema, hub and
frame decoder files. No Vaillant-specific command filter was found in the
transport. Frames carry numeric source/destination, PB/SB and payload, with
broadcast `fe`, master/master ACK and master/slave response paths. CRC-8 uses
polynomial `9b` over escaped bytes; `a9 00` and `a9 01` decode to `a9` and `aa`.
The existing transport was retained unchanged.

An initial comparison used the unchanged upstream C++ frame decoder and Nimbus
Python parser on `heat_request_20261007.log` and `idle_heat_long1.log`: 3,163 valid
telegrams and request/reply pairs matched, covering 14 PBSB commands. Maximum
payload/reply lengths were 16/9 bytes. There were 48 noise items, one truncation
and one CRC error outside that comparison. The initial bench reset the decoder
and inserted SYN boundaries per telegram: this established individual framing,
not continuous-stream synchronization or electrical timing. Vaillant-specific
upstream tests were not evidence of BridgeNet hardware support.

## Register layouts

Adapted from the pinned Nimbus payload decoder and checked against the Aquanext
experiments in the [hardware record](gateway-validation.md):

| Command | Structure |
|---|---|
| `2010`, `200f` | Repeated ID, value, flag |
| `2020` | Repeated ID, value, without flag; decoding received traffic does not authorize transmission |
| `2000` | Request list of two-byte IDs; synchronous reply mask followed by values in request order |
| `2001` | One request ID; synchronous value/min/max response |
| `200e` | One ID followed by value/min/max; deferred answer to a broadcast `2001` |

IDs are written in wire order. First-ID-byte classes `00–1f` and `c0–df` have
one-byte values; `40–7f` have two-byte values. `40–5f` initially came from Nimbus menu
observations; the later [Aquanext counter reads](topics/aquanext/energy.md#native-lifetime-energy-candidates)
also return two-byte words in this class. Other classes have unknown
width; no unsupported class is assigned a guessed size. Two-byte value ordering
is little-endian in the examined data, but width alone does not establish type,
signedness, unit or sentinel interpretation. Nimbus counter-pair semantics and
`7fff` unavailability are not applied universally to Aquanext.

Static analysis of the [Chaffoteaux Honeywell thermostat dump](https://github.com/ysard/ebusd_configuration_chaffoteaux_bridgenet/blob/f91da482a1ec4fa4328190a36197bc5816420c9f/hardware_reversing/flash%2Beeprom.bin.tar.gz)
reported scalar widths 1, 2, 2, 2, 0, 1, 1, 1 bytes for DGTO type bits
5–7 of the first wire byte. This agrees with the supported classes and suggests
additional widths for `20–3f`, `a0–bf` and `e0–ff`; those remain unsupported
without local wire qualification. Its constructor's zone-byte meaning is not
assigned to Aquanext: local multi-value `2010`/`200f` observations require a flag
per value, not one final zone byte. No decoder or transport change follows.

Only full `2000` masks and `00` without values have evidence. The per-register
bitmap interpretation for partial masks remains a hypothesis; production decoding
reports such masks as unsupported. More than eight response IDs cannot be
represented by the implemented single-byte mask. Flag bytes are preserved, not
assumed to be zero. Unknown-width tails and incomplete values stay raw.

A broadcast `2000` can be followed by `200f`; a broadcast `2001` by `200e`.
Transport send completion proves only sending, not a deferred answer. Correlation
uses command/register and a bounded observation window; multiple candidates
remain visible. The protocol does not provide a broadcast transaction ID proving
causality. Register identity must include the device; slave = master + 5 is not
universal and no alias is inferred.

## Cross-source decoder replay

Stage 4 compared production C++ and Python decoding on 3,195 valid historical
telegrams: 32 Aquanext stage 2/3 telegrams and the 3,163 Nimbus telegrams above.
All matched across languages. All Aquanext payloads were supported. Nimbus had
2,778 supported payloads and 385 commands outside scope; unsupported commands
remained raw. For supported payloads, ID/value bytes/flags also matched the pinned
Nimbus decoder. This establishes structural compatibility, not Nimbus device
semantics or support for its physical installation.

Public differential tests cover reordered/mixed-width lists, nonzero flags,
truncated prefixes, malformed lengths, unknown classes, masks and oversized
inputs. These are synthetic edge cases, not additional hardware observations.
Reproduction commands and selected real examples are in
[capture provenance](captures/README.md). Routine test/build reports are not
maintained as research.

## Transport and capture limitations

- Upstream has a 40-request queue and 32-peer table, but uses allocations for
  payloads/callbacks. The whole transport is not allocation-free.
- Its queue cannot be cancelled. A deadline or disabling while transport is
  pending locks rearming until reboot. A started handshake can still complete.
- Upstream rate limiting governs transaction starts/acquisition retries; an
  immediate NAK retry does not necessarily pass through the same rate gate.
  Do not equate an admission limit with an absolute per-physical-frame ceiling.
- Frame callbacks expose logical CRC-valid content, not damaged wire bytes.
  Own transactions are reported through a separate active callback path.
  Upstream fine-grained failures may require DEBUG logs; not all framing errors
  are hub counters. A raw UART stream is needed to investigate malformed traffic.
- Export sequences and drop counters detect instrumented losses, not every
  possible physical/UART loss. Block timestamps and counters are non-atomic;
  capture boundaries can omit part of a final raw frame after its callback.
- Nimbus reports that polling `203b` triggered rediscovery and reboot on another
  user's equipment. This is external evidence, not an Aquanext reproduction.
  No scan/reset experiment was performed here; do not send these commands.

## Open structural questions

- Validate any future partial-mask rule or unknown width class from evidence,
  rather than adapting the parser speculatively.
