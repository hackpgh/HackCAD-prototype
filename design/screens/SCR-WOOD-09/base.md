---
id: SCR-WOOD-09
title: Process chips
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-FAB-1]
satisfies: [F-FAB-1.AC1, F-FAB-1.AC2, F-FAB-1.AC3, F-FAB-1.AC4]
source: [SRC-18#p29, SRC-23#p17, SRC-15#p29]
hash: 4ac34517e3ca
pins: [definition@0.2.0]
---

E1: Chip | every body in the model tree | icon and word: "print" blue, "cut" amber, "laser" red, "CNC" orange, "cast" slate, "bought" pink, "ref" grey
E2: Chip menu | — | the seven processes, each with one line: "Reference only: checked, never made"
E3: Process filter | top of the model tree | "All" and the processes in use
E4: By process | export window | one row per process with its bodies and its files: "Cut · 12 parts · cut list, plans", "Laser · 1 part · DXF"
S1: state ref: → the body is drawn grey and see-through with a lock icon
S2: state filtered: → the tree shows a line "Showing print only · Show all"
S3: state nothing to write: a group has no file format yet or no parts ready → its row is grey with the reason
I1: click a chip → the menu; choosing a process is one undoable step
I2: several bodies selected → the change applies to all of them
I3: Export ▸ "By process" ▸ "Export all" → writes a folder per process
A1: chips are never colour alone; they are announced as "Process: laser"
<!-- file: prose.md -->
Chips live in the model tree of every project type. They are designed here because the woodworking stage is where they first matter.
