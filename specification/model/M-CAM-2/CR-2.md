---
id: M-CAM-2.CR-2
target: M-CAM-2
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are"
from: fc52d950b823
to: 64bfd58ee1ea
---

## Clauses

@ F11 edit
~ operation.settings: map — depths, stepover, tabs, side, {+the preset (gentle, normal or fast), +}and any [-feed-]{+feed, speed+} or [-speed-]{+depth per pass+} the user changed
@ F15 insert after F14
+ material: enum · optional — what is cut, as the bits name it; empty to go by the stock
@ F16 insert after F15
+ tools: list<map> — each bit that the operations use, once, with its number and a copy of its data; numbers stay until somebody asks for new ones
@ F17 insert after F16
+ operation.need: map — what the cut asks of its bit: the narrowest place, an inside corner, a hole, a screw head with its angle, or a line width

## Files

(none)
