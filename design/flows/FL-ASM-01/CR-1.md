---
id: FL-ASM-01.CR-1
target: FL-ASM-01
kind: correction
version: 0.17.4
date: 2026-12-30
issue: "#402"
summary: "design audit (#402): as built - suggested joints are fixed, display and see-through behaviour, fit and feed defaults, text messages, sketch pattern path, unbuilt parts of the assembly and board screens marked with their issues"
pins: [definition@0.12.4]
from: 5818fb9ce48b
to: f1ac7399aa39
---

## Clauses

@ N3 edit
~ action [-"Preview-]{+"Show+} the most likely {+way to seat the part, always as a fixed +}joint" → N4
@ N5 edit
~ decision "Footprint mode with missing [-holes?"-]{+holes? (not built yet, #331; until then → N9)"+} → N8 "yes" | N9 "no"
@ N8 edit
~ action "Cut the missing holes into the [-host"-]{+host (not built yet, #331)"+} → N9

## Files

(none)
