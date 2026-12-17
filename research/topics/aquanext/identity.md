# Aquanext identification

These observations concern the owner's Aquanext Split Inverter installation only.
Dates, firmware revisions, sources and limitations below are retained from the
original records; historical descriptions do not redefine current behavior in
[the user documentation](../../../docs/entities.md).

## Firmware identification

`2002 / 00 00 00` to `7c` returned:

```
00 22 00 03 01 02 07 00 01 00 00 20 20 00 08 00
```

Bytes 4–6 (one-based positions) match P19 MB SW **3.1.2** on the local UI. Strong match
for main board firmware version; other bytes unqualified. The owner inventory records
P20 HMI SW **4.2.8**; that complete version is not present as a direct sequence in this
response. Standard implements the [main-board text diagnostic](../../../docs/entities.md#main-board-firmware-version)
using one initial request; implementation does not add a new hardware validation.
Reading the HMI independently remains a candidate; destination must be
established from actual topology/captures. `2031` serial/identity and `2050` schedule
metadata also remain possible low-priority leads.


## Research status

The main-board request is established. HMI version/topology discovery remains an
open question without a concrete request to implement; retain it here rather
than as an actionable TODO.
