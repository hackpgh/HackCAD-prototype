---
id: SCR-SHELL-02.CR-3
target: SCR-SHELL-02
kind: revision
version: 0.4.5
date: 2026-12-14
issue: "#8"
summary: "as built (#8): the messages for a failed save and for a project type that this computer lacks"
pins: [definition@0.3.0]
from: c18199887801
to: dd7c6b7104ec
---

## Clauses

@ S9 insert after S8
+ state saving failed: the project could not be written → "Can't save: ‹reason›" and "Your changes are still here" with "Save as…" and "Cancel"
@ S10 insert after S9
+ state unknown project type: this computer lacks the type that a space added → a notice says "‹name› opens as ‹type›" and that the project keeps its own type; it waits for nothing

## Files

(none)
