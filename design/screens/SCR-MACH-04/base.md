---
id: SCR-MACH-04
title: Mark as machined
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MACH
serves: [F-MACH-4]
satisfies: [F-MACH-4.AC1, F-MACH-4.AC2]
source: [SRC-22#p8]
hash: a912c7c92a60
pins: [definition@0.2.0]
---

E1: Finish | — | "Ra 0.8", "Ra 1.6", "Ra 3.2", "Ra 6.3" with "smooth as ground" to "visible tool marks"
E2: Faces list | marked faces | name and finish; hover highlights
E3: Tint and symbol | marked faces in the view | pale green with a small finish symbol
S1: state nothing selected: → "Pick the faces that will be machined"
I1: entry: select faces ▸ "Mark as machined"
I2: click a marked face again in the tool → removes its mark
I3: "Show machined faces" in the view menu → tint on or off
A1: the symbol and not only the tint shows the mark
<!-- file: prose.md -->
One mark that three later tools read.
