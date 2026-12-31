---
id: R-ELEC-015
title: First schematic from the netlist
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 15
source: [F-ELEC-3.C11, F-ELEC-3.AC12, SRC-21#p8, SRC-28#p15]
requires: [R-ELEC-001, R-ELEC-014]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-03.E2, SCR-ELEC-03.E3, SCR-ELEC-03.E6, SCR-ELEC-03.S1, SCR-ELEC-03.S2, SCR-ELEC-03.I1, SCR-ELEC-03.I4]
hash: 918f2668a711
pins: [specification@0.21.4]
---

C1: A-ELEC-1 MUST produce a schematic from the netlist with one symbol per part and every net drawn as lines or as net labels, without storing any connection in the schematic.
C2: A-LIB-1 MUST give every electronic library part an ANSI symbol with its pins, and A-ELEC-1 uses a box with pin names for a part without one.
C3: A-ELEC-1 MUST place symbols without overlap and draw lines that do not pass through symbols.
C4: A-ELEC-1 MUST draw a dot where three or more ends of one net meet, and none where lines only cross.
C5: A-ELEC-1 MUST label each symbol with its designator and value.
C6: A-ELEC-1 MUST keep the positions of existing symbols when a part is added, and find room for the new one.
C7: A-UI-1 MUST offer no command in the Schematic view that adds, removes or changes a connection, and say that the view is read-only when one is tried.
V1: The night light's schematic has 6 symbols and 6 nets, and reading its drawn lines and labels back gives the netlist.
<!-- file: TC-1.md -->
---
id: TC-1
title: The drawing says what the netlist says
verifies: [C1, C2, C3, C4, C5]
---

GoogleTest.
Given the night-light circuit, when the schematic is generated, then it has 6 symbols with labels "R1 220 Ω", "R2 10 kΩ", "D1", "S1", "LDR1" and "U1", no two symbol boxes overlap, and no line crosses a symbol box.
And following its lines, dots and labels gives the same 6 nets with the same pins as the netlist.
And two crossing lines of different nets have no dot.
And a test part without a symbol is drawn as a box with its pin names.
<!-- file: TC-2.md -->
---
id: TC-2
title: Adding a part keeps the rest
verifies: [C6]
---

GoogleTest.
Given that schematic, when a capacitor C1 between 5V and GND is added to the netlist, then the 6 old symbols have the same positions and C1 overlaps none of them.
<!-- file: TC-3.md -->
---
id: TC-3
title: Read-only (S9 step 6)
verifies: [C7]
---

Qt Test.
Given the Schematic view, then Wire, Route, Make jumper and Remove connection are disabled; when Delete is pressed on a selected net, then the netlist is unchanged and the hint bar shows the read-only sentence.
<!-- file: prose.md -->
**Requirement.** Clicking Schematic draws the circuit with standard ANSI symbols, straight from the netlist. Every part has one symbol with its designator and value (R1, 220 Ω). Every net is drawn as lines or as matching labels. A dot marks a real junction of three or more ends; lines that only cross have none. Symbols do not overlap, and lines do not run through them. A part without a symbol is drawn as a box with pin names.

Adding a part later leaves the other symbols where they are.

The schematic is for reading. There is no way to draw, delete or change a connection in it, and trying shows "Read-only in this version. Change connections on the breadboard or board."

**Rationale.** The night light's schematic step is accepted in the first electronics stage, so a plain but correct drawing is needed there. R-ELEC-046 adds the better layout, moving symbols and IEC symbols.

**Verification.** A core test reads the drawing back into a netlist and compares. A shell test looks for editing commands.
