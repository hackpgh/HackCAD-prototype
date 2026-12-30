---
id: DLG-ASM-01.CR-3
target: DLG-ASM-01
kind: correction
version: 0.17.4
date: 2026-12-30
issue: "#402"
summary: "design audit (#402): as built - suggested joints are fixed, display and see-through behaviour, fit and feed defaults, text messages, sketch pattern path, unbuilt parts of the assembly and board screens marked with their issues"
pins: [definition@0.12.4]
from: 9c1088d3d025
to: 6ce1b2939f06
---

## Clauses

@ S4 insert after S3
+ state wrong picks: what was picked cannot form this type, or both picks are on one part → the reason, such as what a joint of this type needs, or that a part cannot be joined to itself; nothing is added

## Files

(none)
