---
id: UC-WOOD-01.CR-2
target: UC-WOOD-01
kind: correction
version: 0.17.3
date: 2026-12-27
issue: "#371"
summary: "design audit (#371): woodworking screens, use cases and flow as built, the new criteria for measured sizes and refused cabinet sizes, the link of a printer value, decimals where a length is no whole 1/32 in, Space in Test fit"
pins: [definition@0.12.3]
from: 4758cec47ef9
to: 47ae04fb23d1
---

## Clauses

@ meta.satisfies
- [F-WOOD-1.AC1, F-WOOD-1.AC2, F-WOOD-1.AC3, F-WOOD-1.AC5, F-WOOD-2.AC1, F-WOOD-2.AC2, F-WOOD-2.AC4, F-WOOD-3.AC1, F-WOOD-3.AC3, F-WOOD-3.AC4, F-WOOD-3.AC5, F-WOOD-8.AC1, F-WOOD-8.AC2, F-WOOD-8.AC3, F-WOOD-8.AC4]
+ [F-WOOD-1.AC1, F-WOOD-1.AC2, F-WOOD-1.AC3, F-WOOD-1.AC5, F-WOOD-1.AC6, F-WOOD-2.AC1, F-WOOD-2.AC2, F-WOOD-2.AC4, F-WOOD-3.AC1, F-WOOD-3.AC3, F-WOOD-3.AC4, F-WOOD-3.AC5, F-WOOD-8.AC1, F-WOOD-8.AC2, F-WOOD-8.AC3, F-WOOD-8.AC4]
@ S5 edit
~ {+The member opens +}Test [-fit-]{+fit,+} [-runs;-]{+which has already run;+} SCR-WOOD-04 reads "All joints fit".
@ X2 edit
~ S4 — the two parts do not meet → [-the-]{+both+} [-type-]{+are+} [-is-]{+outlined+} [-grey-]{+in+} [-with-]{+amber and+} the [-reason-]{+panel says how far apart they are+}
@ X3 edit
~ S5 — a gap or overlap is found → [-amber-]{+an+} outline with its [-size;-]{+size, amber for a gap, red and hatched for an overlap;+} Fix fit closes it, or the member edits the part
@ X4 insert after X3
+ S1 — the sheet at hand measures otherwise → the member saves the measured size on SCR-WOOD-01, and Reset to library takes it back

## Files

(none)
