---
id: SCR-WOOD-09.CR-7
target: SCR-WOOD-09
kind: correction
version: pending
date: 2026-12-30
issue: "#418"
summary: the texts about placed parts belong to states, not to elements that are always there (#418)
pins: [definition@0.12.4]
from: 9fc28e293393
to: c56b106b6e3e
---

## Clauses

@ E4 edit
~ By process | export window, a window of its own | one row per process with its bodies and its files: "Cut · ‹n› parts · cut-list.csv, plans.pdf", "Laser · 1 part · ‹stock›.dxf", "3D print · ‹n› parts · ‹project›.3mf"; a project with a circuit or a board also has "Electronics · 1 list · wiring-list.csv"; the names of the bodies stand under the title; ‹n› counts each part as often as it is [-placed, and "Not -]placed[- in Assembly: ‹names›" names the drawn parts that are not placed while others are-]
@ S10 insert after S9
+ state not placed: drawn parts are not placed in Assembly while others are → their row names them after the others, "Not placed in Assembly: ‹names›"

## Files

(none)
