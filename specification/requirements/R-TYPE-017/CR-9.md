---
id: R-TYPE-017.CR-9
target: R-TYPE-017
kind: correction
version: 0.21.4
date: 2026-12-30
issue: 402
summary: "audit (#402): mark_machined is a tool of machining projects, as built"
from: a2cb009eb642
to: 9bc29376da5c
---

## Clauses

@ C2 edit
~ A-PROF-1 MUST list in each built-in type profile only its own tools: woodworking `cut_from_stock`, `glue_up`, `joinery`, `cabinet`, `drawers`, `turning`, `engrave`, `inlay`, `cut_list`, `print_plans`, `arrange`, `exploded_view`, `text`; print3d `split`, `shell`, `draft`, `fits`, `print_features`, `edge_profile`, `colour`, `orient`, `text`; electronics `board`, `place_part`, `route`, `enclosure`, `design_check`; machining `metal_bar`, `hole_wizard`, `thread`, `pocket`, `chamfer`, [-`tolerance`.-]{+`tolerance`, `mark_machined`.+}

## Files

(none)
