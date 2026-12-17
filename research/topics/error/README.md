# Active error indication and no-fault state

Status: open research, without an identified active-error read request.
This is not ready implementation work. Stored P30 history is a separate,
[implemented diagnostic](../../../docs/entities.md#error-history).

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

The [supplied Aquanext CSV](../../../reference/ebusd/config/aquanext.csv)
declares Error code as a received `2004` broadcast, not an explicit read.
The current [entity behavior](../../../docs/entities.md#business-entities-aquanext)
retains its first byte as a raw decimal value, with no qualified Aquanext error
labels or no-fault indication. No register, destination/payload combination or
other concrete request for reading the active fault has been identified.
The known `2002 / 04 xx` queries read historical records and do not establish
whether a fault is active now.

## External lead and its limits

The community [BridgeNet error-protocol research](https://github.com/ysard/ebusd_configuration_chaffoteaux_bridgenet#protocol-for-the-errors),
reviewed on 17 December 2026, describes `2004` appearance/disappearance events
on other equipment, with information beyond the first code byte. This suggests
an event-based state model, potentially without periodic healthy-state broadcasts.
It is a hypothesis for Aquanext, not a concrete read lead or a qualified decoder.
A first-byte-only display could be insufficient to distinguish an active fault
from its resolution if Aquanext uses that model.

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
