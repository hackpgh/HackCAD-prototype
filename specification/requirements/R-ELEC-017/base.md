---
id: R-ELEC-017
title: Promote a breadboard
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 17
source: [F-ELEC-4.C1, F-ELEC-4.C2, F-ELEC-4.C3, F-ELEC-4.AC1, F-ELEC-4.AC2, SRC-21#p9, SRC-28#p12]
requires: [R-ELEC-007, R-ELEC-009, R-ELEC-014]
constrained_by: [A-ELEC-1, A-PROF-1, A-UI-1]
design: [SCR-ELEC-01.E10, DLG-ELEC-02.E1, DLG-ELEC-02.E2, DLG-ELEC-02.E3, DLG-ELEC-02.E4, DLG-ELEC-02.E5, DLG-ELEC-02.E6, DLG-ELEC-02.E7, DLG-ELEC-02.E8, DLG-ELEC-02.S1, DLG-ELEC-02.S2, DLG-ELEC-02.S3, DLG-ELEC-02.I1, DLG-ELEC-02.I2, DLG-ELEC-02.I3]
hash: eb9b51c8200d
pins: [specification@0.21.4]
---

C1: A-ELEC-1 MUST create from a breadboard a new milled-board or perfboard layout over the same netlist, leaving the breadboard unchanged, as one command.
C2: A-ELEC-1 MUST read every joined group and wire of the breadboard as connections and add those missing from the netlist before it promotes.
C3: A-ELEC-1 MUST turn each rail in use into a named net: GND when it holds a ground pin, the supply pin's voltage ("5V", "3V3") when it holds one supply pin, and otherwise the name the member gives in the dialog.
C4: A-UI-1 MUST ask for board size, copper sides, machine and bit, parts side and priority in one dialog, starting with Fit to parts, Single-sided, the project's CNC and its isolation bit, Bare side and Fewest jumpers.
C5: A-PROF-1 MUST supply the stock blanks, at least 70 × 50 mm and 100 × 70 mm.
C6: A-ELEC-1 MUST place the parts in the arrangement they had on the breadboard, centred on the board and with one scale per axis of at most 1, the largest at which every part outline stays 2 mm inside the board edge.
C7: A-ELEC-1 MUST put parts that are not on the breadboard in a free place beside the others, and list them.
C8: A-ELEC-1 MUST refuse a blank on which a part or the total of the part outlines cannot fit, with the smallest size that holds the arrangement.
C9: A-ELEC-1 MUST start every connection of the new board as an airwire, and a controller in sockets with its socket footprint (1.0 mm drills).
C10: A-ELEC-1 MUST place the parts of a promoted perfboard on its holes in their breadboard arrangement, with every connection unmade.
V1: The night light on a 70 × 50 mm blank has the same 6 parts and left-to-right order as the breadboard, 10 airwires, and nets 5V and GND.
<!-- file: TC-1.md -->
---
id: TC-1
title: Night light to a 70 × 50 mm board (S9 step 7)
verifies: [C1, C2, C6, C9]
---

GoogleTest.
Given the wired night light, when it is promoted to 70 × 50 mm single-sided, then the project has one more layout of type milled, the breadboard is byte-identical, the board has 6 parts whose outlines are at least 2 mm inside the edge, their left-to-right order equals the breadboard's, and there are 10 airwires and no traces.
And U1's 30 holes are 1.0 mm.
Given a breadboard with a wire whose connection was missing from the netlist, then the netlist has it after promoting.
<!-- file: TC-2.md -->
---
id: TC-2
title: Rails to nets
verifies: [C3]
---

GoogleTest.
Given rails in use that hold U1's 5V pin and U1's GND pin and have no net, when the breadboard is promoted, then the nets are named 5V and GND.
Given a rail that holds only resistor leads, then promoting without a name returns `rail_needs_name` with that rail, and with the name "VMOT" creates that net.
<!-- file: TC-3.md -->
---
id: TC-3
title: Too small, missing parts and perfboard
verifies: [C7, C8, C10]
---

GoogleTest.
When the night light is promoted to 30 × 20 mm, then it is refused with a smallest size of at least 43 mm on the longer side, the length of a Nano.
Given a circuit with C1 not on the breadboard, then C1 is on the new board, overlaps no part, and is listed.
When it is promoted to a perfboard that fits the parts, then every pin is on a hole, the relative hole distances equal the breadboard's, and 10 connections are unmade.
<!-- file: TC-4.md -->
---
id: TC-4
title: The dialog
verifies: [C4, C5]
---

Qt Test.
Given the Breadboard view, when Promote and Milled board are clicked, then the five settings show their starting values, the size list has Fit to parts, 70 × 50 mm and 100 × 70 mm, and the rules under the bit read "Traces 0.6 mm, gaps 0.4 mm" for the 30° bit.
When 70 × 50 mm and Promote are clicked, then the Board view opens and the tree shows a milled board with the CNC chip.
<!-- file: prose.md -->
**Requirement.** Promote turns a breadboard into a milled board or a perfboard in the same project. Rows, rails and wires are read as connections, and the new layout uses the same netlist. The breadboard is kept as it is.

One dialog asks for:

| Setting | Starts as |
|---|---|
| Board size | Fit to parts; or a stock blank such as 70 × 50 or 100 × 70 mm |
| Copper sides | Single-sided |
| Machine and bit | the project's CNC and its isolation bit; the resulting trace rules are shown |
| Parts side | Bare side, soldered on the copper side |
| Priority | Fewest jumpers; or Smallest board |

Rails become named nets: GND, or the voltage of the supply pin on them, such as 5V or 3V3. If that is not clear, the dialog asks for a name.

Parts keep the arrangement they had on the breadboard, centred on the board. If the arrangement is larger than the board, it is drawn together along that direction, so that every part stays 2 mm inside the edge. Parts missing from the breadboard are put beside the others and listed. A blank that is too small is refused with the smallest size that works. Connections start as airwires, ready for Route assist or auto layout. A Nano in sockets gets 1.0 mm holes.

**Rationale.** The member tested this arrangement, so the board should still look like it (SRC-28#p13). The night light is about 74 mm long on the breadboard and the blank is 70 mm, so some drawing together is needed; how that is done is assumed, as is the 2 mm edge. Parts that end up overlapping are shown by the design check.

**Verification.** Core tests promote the night light to both kinds of board. A shell test does step 7 of the tutorial.
