---
id: R-ELEC-045
title: Show as breadboard
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 45
source: [F-ELEC-3.C10, F-ELEC-3.AC10, SRC-15#p32, SRC-28#p12]
requires: [R-ELEC-007, R-ELEC-014]
constrained_by: [A-ELEC-2, A-ELEC-1, A-UI-1]
design: [SCR-ELEC-01.E1, SCR-ELEC-01.I1, SCR-ELEC-01.I2]
hash: e3c3cd5b0bb8
pins: [specification@0.21.4]
---

C1: A-ELEC-2 MUST create from the netlist a breadboard layout in which every part sits in an allowed position of R-ELEC-004 and every connection is made by joined holes or flat wires.
C2: A-ELEC-2 MUST use a half breadboard when the parts fit and a full one otherwise, and up to four full ones side by side, joined by flexible wires.
C3: A-ELEC-2 MUST place two-row parts across the channel and give the main supply and ground nets the top rails.
C4: A-ELEC-2 MUST list parts that have no through-hole legs as not shown, with the reason, and place the rest.
C5: A-ELEC-1 MUST keep the result as a normal layout that can be edited, and leave the board it was made from and the netlist unchanged.
C6: A-UI-1 MUST open the existing breadboard layout instead of making another, and offer to draw it again after a confirmation.
V1: A breadboard picture of the milled night light holds 6 parts on a half breadboard with 0 unmade connections.
<!-- file: TC-1.md -->
---
id: TC-1
title: Night light and a larger circuit
verifies: [C1, C2, C3, C5]
---

GoogleTest.
Given the milled night light in a project without a breadboard, when it is shown as a breadboard, then a half breadboard holds 6 parts, all in allowed positions, with 0 unmade and 0 extra connections, the Nano straddles the channel, the top rails carry 5V and GND, and the board and netlist are byte-identical to before.
Given a circuit with two Nanos and 12 resistors, then a full breadboard or more is used with 0 unmade connections.
<!-- file: TC-2.md -->
---
id: TC-2
title: Parts without legs
verifies: [C4]
---

GoogleTest.
Given a circuit with one surface-mounted chip, then the chip is listed as not shown and the other parts are placed.
<!-- file: TC-3.md -->
---
id: TC-3
title: From the switcher
verifies: [C6]
---

Qt Test.
Given a project with only a board, when Breadboard and then Show as breadboard are clicked, then the breadboard opens and is in the tree.
When a part is moved, another view is opened and Breadboard is clicked again, then the moved part is where it was put and there is still one breadboard layout.
<!-- file: prose.md -->
**Requirement.** Any board can be shown as a breadboard. HackCAD places the circuit's parts on a half breadboard (or a full one, or several, if they do not fit) and adds wires until every connection is made. Chips and controller boards sit across the channel, and the main supply and ground use the top rails. All positions follow the normal rules for placing parts.

The picture is kept with the project and can be tidied like any breadboard. Making it changes neither the board nor the circuit. Parts that cannot go on a breadboard, such as surface-mounted ones, are listed. If the project already has a breadboard, that one is opened; drawing it again needs a confirmation.

**Rationale.** Members who cannot read a schematic always have a version they recognise (SRC-28#p12). A jumper on the board is only a connection here. The limit of four breadboards is assumed.

**Verification.** Core tests make breadboards for both tutorial circuits and count open connections. A shell test uses it from a project that started with a board.
