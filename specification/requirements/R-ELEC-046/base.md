---
id: R-ELEC-046
title: Schematic layout, tidying and symbol styles
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 46
source: [F-ELEC-3.C11, F-ELEC-3.AC11, SRC-15#p31, SRC-21#p8, SRC-28#p15]
requires: [R-ELEC-015]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-03.E3, SCR-ELEC-03.E4, SCR-ELEC-03.E5, SCR-ELEC-03.I2, SCR-ELEC-03.I3, SCR-ELEC-03.A1]
hash: 4adb257a8828
pins: [specification@0.21.4]
---

C1: A-ELEC-1 MUST lay out a new schematic with supply symbols above the parts they feed, ground symbols below, the controller in the middle, and parts that drive it on its left and parts that it drives on its right.
C2: A-ELEC-1 MUST group the controller's pins in its symbol by function: power, ground, analog, digital and bus pins.
C3: A-ELEC-1 MUST replace a line by a net label at each end when it would cross more than 3 other lines or be longer than half the drawing's width.
C4: A-ELEC-1 MUST let a symbol be moved on a 2.54 mm grid, and turned, with its lines following, as one undoable command that does not touch the netlist.
C5: A-ELEC-1 MUST keep the position of every symbol in the project, unaffected by changes on a board or breadboard.
C6: A-LIB-1 MUST give every electronic part an IEC symbol beside its ANSI symbol, and A-ELEC-1 keeps the chosen style per project, ANSI to start.
C7: A-ELEC-1 MUST lay out every symbol again on Tidy layout, after a confirmation, as one undo step.
V1: Moving R1 on the board leaves the schematic file section byte-identical; switching to IEC changes R1 from a zigzag to a box.
<!-- file: TC-1.md -->
---
id: TC-1
title: Layout of the night light
verifies: [C1, C2, C3]
---

GoogleTest.
Given the night-light circuit, when the schematic is laid out anew, then every 5V symbol is above and every GND symbol below the part it is joined to, U1's centre is within the middle third, the button and the sensor are left of U1, and R1 and D1 are right of it.
And U1's symbol lists 5V under power, GND twice under ground, A0 under analog, and D2 and D9 under digital.
Given a circuit with a bus of 8 lines across the drawing, then none of its lines crosses more than 3 others.
<!-- file: TC-2.md -->
---
id: TC-2
title: Positions last
verifies: [C4, C5, C7]
---

GoogleTest.
Given the schematic with R1 moved by 25.4 mm and turned, when R1 is moved on the board and the project is saved and opened, then the schematic's positions are the same and the netlist is unchanged.
When Tidy layout is run and undone, then R1 is where it was moved to.
<!-- file: TC-3.md -->
---
id: TC-3
title: Styles and moving on screen
verifies: [C4, C6]
---

Qt Test.
Given the Schematic view, when R1 is dragged, then its lines stay joined to it and the position is on the grid.
When IEC is chosen, then R1 uses its IEC symbol, also after reopening the project; a new project starts with ANSI.
Given the built-in library, then every electronic part has both symbols.
<!-- file: prose.md -->
**Requirement.** The schematic gets a proper layout: supply at the top, ground at the bottom, the controller in the middle with its pins grouped by function, inputs on its left and outputs on its right. Lines that would be long or cross many others are replaced by matching net labels.

Symbols can be moved and turned to tidy the drawing, and their lines follow. The positions are kept in the project, and nothing that happens on a board or breadboard disturbs them. Tidy layout starts over, after a question.

Symbols are ANSI to start with, as used in the US. IEC symbols can be chosen for the project; R1 then changes from a zigzag to a box.

Connections still cannot be changed here. Printing and exporting the schematic come after 1.0.

**Rationale.** This completes the first drawing of R-ELEC-015. The schematic is generated from nets, so moving a symbol is only a matter of looks (SRC-28#p15). When a line becomes a label is assumed.

**Verification.** Core tests check the order of symbols and that positions persist. A shell test moves a symbol and changes the style.
