---
id: F-WOOD-2.CR-1
target: F-WOOD-2
kind: clarification
version: 0.12.3
date: 2026-12-27
issue: 371
summary: "definition audit (#371): requires F-FAB-1 for the cut process; refusal of a too large part made measurable"
from: 623de5412820
to: fbf38b97b070
---

## Clauses

@ meta.requires
- [F-WOOD-1, F-FEAT-1]
+ [F-WOOD-1, F-FEAT-1, F-FAB-1]
@ AC4 replace
- A part larger than its stock is refused with the reason (UC-1).
+ A part longer or wider than the largest piece of its stock, in the way its grain runs, is refused and the size that is exceeded is named; a part of a stock without grain may lie either way until a direction is picked (UC-1).

## Files

(none)
