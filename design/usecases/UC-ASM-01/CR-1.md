---
id: UC-ASM-01.CR-1
target: UC-ASM-01
kind: correction
version: 0.17.4
date: 2026-12-30
issue: "#402"
summary: "design audit (#402): as built - suggested joints are fixed, display and see-through behaviour, fit and feed defaults, text messages, sketch pattern path, unbuilt parts of the assembly and board screens marked with their issues"
pins: [definition@0.12.4]
from: 18e6f79ec34c
to: d86a609e58f6
---

## Clauses

@ S1 replace
- While dragging, matching holes and faces on the target light up (SCR-ASM-01).
+ The member drops a library part on a hole, a shaft or a flat face of a placed part (SCR-ASM-01); lighting up what matches while the part is still dragged is not built yet (#331).
@ S2 edit
~ On [-release,-]{+the drop,+} the most likely [-joint-]{+way to seat it+} is [-previewed;-]{+previewed, always as a fixed joint;+} the member presses Enter to accept.
@ X2 edit
~ S3 — the two picks cannot form this joint → the panel says what [-is-]{+the+} [-missing,-]{+type needs,+} such as "A slider {+joint +}needs a straight [-edge or-]{+edge,+} a flat face [-on-]{+or+} [-each-]{+something+} [-part".-]{+round" and more.+}

## Files

(none)
