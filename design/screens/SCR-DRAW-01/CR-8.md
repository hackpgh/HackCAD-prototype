---
id: SCR-DRAW-01.CR-8
target: SCR-DRAW-01
kind: clarification
version: 0.17.1
date: 2026-12-25
issue: "#354"
summary: "design audit (#354): brought in line with the built app: missing relations, stale steps and mockups"
pins: [definition@0.12.1]
from: 1e6da718522c
to: e71fd2875eca
---

## Clauses

@ meta.satisfies
- [F-DRW-1.AC1, F-DRW-1.AC3, F-DRW-1.AC4, F-DRW-1.AC5, F-DRW-1.AC6, F-DRW-1.AC8, F-DRW-1.AC9, F-DRW-1.AC10, F-DRW-2.AC1, F-DRW-2.AC2, F-DRW-2.AC4, F-DRW-3.AC1, F-DRW-3.AC3, F-DRW-4.AC1, F-DRW-4.AC2, F-DRW-4.AC4]
+ [F-DRW-1.AC1, F-DRW-1.AC3, F-DRW-1.AC4, F-DRW-1.AC5, F-DRW-1.AC6, F-DRW-1.AC8, F-DRW-1.AC9, F-DRW-1.AC10, F-DRW-2.AC1, F-DRW-2.AC2, F-DRW-2.AC4, F-DRW-3.AC1, F-DRW-3.AC3, F-DRW-4.AC1, F-DRW-4.AC2, F-DRW-4.AC4, F-DRW-3.AC4]
@ E6 edit
~ Hole table | holes of the chosen view | columns "Hole", "X", "Y", "Size", "Depth", with the tag of each row beside its hole and "0,0" at the point they are measured from; can be dragged like a view; {+a hole keeps its tag while its size stays, and a tag is never given twice; +}one that is higher than the sheet goes on beside itself; when the part loses its last hole it says "No holes face this view"

## Files

(none)
