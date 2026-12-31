---
id: SCR-WOOD-09.CR-6
target: SCR-WOOD-09
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
pins: [definition@0.12.4]
from: 7820df6a1e63
to: 9fc28e293393
---

## Clauses

@ E4 edit
~ By process | export window, a window of its own | one row per process with its bodies and its files: "Cut · ‹n› parts · cut-list.csv, plans.pdf", "Laser · 1 part · ‹stock›.dxf", "3D print · ‹n› parts · ‹project›.3mf"; a project with a circuit or a board also has "Electronics · 1 list · wiring-list.csv"; the names of the bodies stand under the [-title-]{+title; ‹n› counts each part as often as it is placed, and "Not placed in Assembly: ‹names›" names the drawn parts that are not placed while others are+}

## Files

(none)
