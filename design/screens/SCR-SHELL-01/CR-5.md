---
id: SCR-SHELL-01.CR-5
target: SCR-SHELL-01
kind: correction
version: pending
date: 2026-12-24
issue: "#60"
summary: "as built (#60): the member's own samples stay while the space is offline, as they are on this computer; publishing goes on beside the window"
pins: [definition@0.11.2]
from: b02a5464244a
to: 8c575dd37d69
---

## Clauses

@ S7 edit
~ state samples unavailable: the space library cannot be reached → "Samples" shows HackCAD's own [-samples-]{+samples, the member's own+} and "Space samples are offline"; the rest of the screen works

## Files

(none)
