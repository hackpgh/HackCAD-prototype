---
id: SCR-SHELL-04.CR-3
target: SCR-SHELL-04
kind: correction
version: 0.8.3
date: 2026-12-16
issue: "#18"
summary: "as built (#18): the arrows (one for each direction, at most 12, none for a size), the words in the hint bar, Lock position on a shape or an empty place, the rebuild time after the message of the status bar, and what the solver says of whole shapes"
pins: [definition@0.4.3]
from: 9baac28eed3e
to: 3216577ed5d1
---

## Clauses

@ E4 edit
~ Message area | the active workspace | what is still free in a sketch ("2 things free: height, position"), [-or-]{+and for a few seconds+} the time of the last [-rebuild-]{+rebuild, after it or alone; where a click does something the text is underlined and its tooltip says what+}

## Files

(none)
