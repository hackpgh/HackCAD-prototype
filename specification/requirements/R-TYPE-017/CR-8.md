---
id: R-TYPE-017.CR-8
target: R-TYPE-017
kind: correction
version: pending
date: 2026-12-28
issue: "#84"
summary: "as built (#84): metal sizes from two dealers' lists with the alloys they name, the length in the properties of the tool Metal bar, metal kept out of the lists for wood"
from: 9518a60b0375
to: a2cb009eb642
---

## Clauses

@ C2 edit
~ A-PROF-1 MUST list in each built-in type profile only its own tools: woodworking `cut_from_stock`, `glue_up`, `joinery`, `cabinet`, `drawers`, {+`turning`, `engrave`, `inlay`, `cut_list`, `print_plans`, +}`arrange`, `exploded_view`, `text`; print3d `split`, `shell`, `draft`, `fits`,{+ `print_features`, `edge_profile`,+} `colour`, `orient`, `text`; electronics `board`, `place_part`, `route`, `enclosure`, `design_check`; machining {+`metal_bar`, +}`hole_wizard`, `thread`, `pocket`, `chamfer`, `tolerance`.

## Files

(none)
