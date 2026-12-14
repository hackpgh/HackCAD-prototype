---
id: UC-1
title: Use a KiCad board in a project
---

Actor: a member whose board is designed in KiCad and ordered from a fab house.
Precondition: the board is saved as a `.kicad_pcb` file, or as KiCad's STEP export.
Goal: have the real board in the project so a case can be built around it.
Outcome: the project holds a read-only board with the same outline, holes, parts and connectors as the file.
