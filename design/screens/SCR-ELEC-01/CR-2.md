---
id: SCR-ELEC-01.CR-2
target: SCR-ELEC-01
kind: correction
version: 0.16.13
date: 2026-12-22
issue: "#115"
summary: "as built (#115): the first part makes the netlist too when no layout comes first (R-ELEC-001 C1); Export circuit sits in the File menu and the search until the breadboard view is built, grey while there are no parts (SCR-ELEC-01 E15)"
pins: [definition@0.11.1]
from: 5c9950b6faf5
to: 5b233e1353ec
---

## Clauses

@ E15 edit
~ Export circuit | — | in the view's [-menu;-]{+menu, and until the view is built in the File menu and the search of an electronics project;+} saves the circuit as a `.json` file for [-HackBench-]{+HackBench; grey, with "The circuit has no parts yet.", while the netlist has no parts+}

## Files

(none)
