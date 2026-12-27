---
id: UC-WOOD-02.CR-3
target: UC-WOOD-02
kind: correction
version: 0.17.3
date: 2026-12-27
issue: "#371"
summary: "design audit (#371): woodworking screens, use cases and flow as built, the new criteria for measured sizes and refused cabinet sizes, the link of a printer value, decimals where a length is no whole 1/32 in, Space in Test fit"
pins: [definition@0.12.3]
from: 77b3c64c7cf1
to: 5997948961d2
---

## Clauses

@ meta.satisfies
- [F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC3, F-WOOD-4.AC4, F-WOOD-4.AC5]
+ [F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC3, F-WOOD-4.AC4, F-WOOD-4.AC5, F-WOOD-4.AC6]
@ S3 edit
~ [-The-]{+With the cabinet selected the+} member clicks [-the-]{+Add+} [-front-]{+drawers+} [-opening, then Drawers;-]{+(DLG-WOOD-01);+} sets 3, Graduated and the slides.
@ X3 insert after X2
+ S1 — the size leaves no room inside → it is refused with the smallest size that works, and the member types another

## Files

(none)
