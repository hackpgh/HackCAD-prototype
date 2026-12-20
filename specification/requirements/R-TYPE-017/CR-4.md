---
id: R-TYPE-017.CR-4
target: R-TYPE-017
kind: correction
version: 0.19.12
date: 2026-12-20
issue: "#41"
summary: "As built (#41): Draft is an own tool of 3D print, after Shell (print3d split, shell, draft, fits, colour, orient, text), so that moulds and printed parts that come out of a mould find it beside Shell"
from: 2906f09145e6
to: 0d01c185f152
---

## Clauses

@ C2 edit
~ A-PROF-1 MUST list in each built-in type profile only its own tools: woodworking `cut_from_stock`, `joinery`, `arrange`, `exploded_view`, `text`; print3d `split`, `shell`, {+`draft`, +}`fits`, `colour`, `orient`, `text`; electronics `board`, `place_part`, `route`, `enclosure`, `design_check`; machining `hole_wizard`, `thread`, `pocket`, `chamfer`, `tolerance`.

## Files

(none)
