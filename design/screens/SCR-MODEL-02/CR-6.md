---
id: SCR-MODEL-02.CR-6
target: SCR-MODEL-02
kind: correction
version: 0.13.4
date: 2026-12-19
issue: "#258"
summary: "as built (#258 audit): E2, a sketch step's picture shows its drawing over the part before it, also for a first sketch with no body, and in the hover card (#253)"
pins: [definition@0.8.1]
from: c065b12dedfb
to: 6f436c3afe82
---

## Clauses

@ E2 edit
~ Step picture | off-screen render of the part just after the step, drawn at 160 × 110 px and shown at 128 × 88 px, 3/4 view from front-right-top | above the name when pictures are shown; the step's change is orange.{+ A sketch step shows its drawing as a selected sketch shows in the model (its plane's light rectangle, its regions lightly filled, its shapes in the accent colour) over the part before it; an empty sketch shows its plane as large as the origin planes, and while the part has no body yet the picture fits the sketches. The hover card of E6 draws sketch steps the same way.+}

## Files

(none)
