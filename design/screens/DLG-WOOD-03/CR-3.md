---
id: DLG-WOOD-03.CR-3
target: DLG-WOOD-03
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
pins: [definition@0.12.4]
from: d47c0a42583e
to: 50278afcde87
---

## Clauses

@ S3 edit
~ state parts [-that-]{+left+} [-cannot be computed:-]{+out:+} a step of a part has [-failed-]{+failed, or a drawn part is not placed in Assembly while others are+} → amber "Cannot be computed,{+ no page and not in the cut list: ‹names›" or "Not placed in Assembly,+} no page and not in the cut list: ‹names›"; the other sheets can be exported

## Files

(none)
