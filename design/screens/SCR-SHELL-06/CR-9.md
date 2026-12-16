---
id: SCR-SHELL-06.CR-9
target: SCR-SHELL-06
kind: correction
version: 0.8.8
date: 2026-12-16
issue: "#36"
summary: "as built (#36): the bottom view has the front at its upper side, dotted outlines and dashed pockets, and no ghosts of an outdated model"
pins: [definition@0.4.3]
from: 3e469dd3b70b
to: d3fede7b5e66
---

## Clauses

@ E4 edit
~ View label "Bottom (flipped on X)" | the camera | top centre of the viewport, {+beside the corner widget or at the bottom where there is no room, +}only in the bottom view
@ E5 edit
~ Front/back marker | the model's front direction | "FRONT" and "BACK" at the matching edges of the part, {+small letters without a box, +}only in the bottom view
@ S1 edit
~ state bottom view: → E4 and E5 show, the {+outlines of the +}top's features are faint{+ dotted+} ghosts, and slots hidden below the surface are [-dashed-]{+dashed; a view turned, tilted or rolled by more than 1° has none of them+}

## Files

(none)
