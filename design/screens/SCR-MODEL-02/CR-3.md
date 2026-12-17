---
id: SCR-MODEL-02.CR-3
target: SCR-MODEL-02
kind: correction
version: 0.8.21
date: 2026-12-17
issue: "#33"
summary: "as built (#33): step pictures and Split view — the pictures button at the end of the bar, the right pane is the 3D view itself (Part as rolled back), a face click closes the split, hc_fetch_shape_mesh, 128 x 88 in the bar"
pins: [definition@0.4.6]
from: 84a06592c359
to: 92b9fcd6b033
---

## Clauses

@ E2 edit
~ Step picture | off-screen render of the part just after the step, [-about-]{+drawn at+} 160 × 110{+ px and shown at 128 × 88+} px, 3/4 view from front-right-top | above the name when pictures are shown; the step's change is orange.
@ E6 edit
~ Hover preview | enlarged picture of the hovered step in the viewport's lower-right corner, above the status pill | [-has-]{+shows the step's place ("Step 2 of 7 · Sketch 1") and key value,+} a "Split view (V)" button and the line "Click the step to roll back to it".
@ E7 edit
~ Show pictures / Hide pictures | [-follows-]{+small button at+} the [-toolbar's-]{+right+} [-picture-]{+end of the bar; a+} setting{+ of the member, on in guided mode until it is chosen+} | expanded cards or compact chips.

## Files

(none)
