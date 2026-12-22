---
id: R-ELEC-001.CR-1
target: R-ELEC-001
kind: correction
version: 0.20.16
date: 2026-12-22
issue: "#115"
summary: "as built (#115): the first part makes the netlist too when no layout comes first (R-ELEC-001 C1); Export circuit sits in the File menu and the search until the breadboard view is built, grey while there are no parts (SCR-ELEC-01 E15)"
from: 75a3e3024d4e
to: 83b23d710ff1
---

## Clauses

@ C1 edit
~ A-ELEC-1 MUST keep at most one netlist per project, created empty with the first board or {+layout, or with the first part when no +}layout{+ comes before it,+} and shared by every board, proto-board and schematic layout of that project.

## Files

(none)
