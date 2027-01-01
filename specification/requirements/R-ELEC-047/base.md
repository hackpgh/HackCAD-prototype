---
id: R-ELEC-047
title: Printable build sheet
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 47
source: [F-ELEC-8.C1, F-ELEC-8.C2, F-ELEC-8.AC1, F-ELEC-8.AC2, F-ELEC-8.AC3, F-ELEC-8.AC4, F-ELEC-8.AC5, SRC-21#p13, SRC-28#p11]
requires: [R-ELEC-006, R-ELEC-018]
constrained_by: [A-ELEC-1, A-DRW-1, A-XCH-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-08.E1, SCR-ELEC-08.E2, SCR-ELEC-08.E3, SCR-ELEC-08.E4, SCR-ELEC-08.E5, SCR-ELEC-08.E6, SCR-ELEC-08.E7, SCR-ELEC-08.E8, SCR-ELEC-08.E9, SCR-ELEC-08.E10, SCR-ELEC-08.E11, SCR-ELEC-08.S1, SCR-ELEC-08.S2, SCR-ELEC-08.S3, SCR-ELEC-08.I1, SCR-ELEC-08.I2, SCR-ELEC-08.A1, UXR-ELEC-004]
hash: 9af890d7fdbd
pins: [specification@0.21.4]
---

C1: A-DRW-1 MUST lay out for any milled board or proto board a sheet with the top view and the underside view at 1:1, the underside mirrored left to right with readable text.
C2: A-DRW-1 MUST show parts, designators and wires or jumpers in the top view, and copper, bridges, cuts and pads in the underside view.
C3: A-ELEC-1 MUST order the assembly by the part's class in the library (jumpers, sockets and modules in sockets, resistors, diodes and LEDs, switches, sensors, then all others by height), and within a class by designator number.
C4: A-ELEC-1 MUST list jumpers and wires with name, length in inches and millimetres and colour, strip cuts with strip and hole, holes grouped by diameter with what they are for, and parts to buy with quantity and value.
C5: A-XCH-1 MUST write the sheet as a PDF whose 50 mm scale bar measures 50.0 ± 0.1 mm in the file.
C6: A-UI-1 MUST print at 100% without fitting to the page, on Letter or A4.
C7: A-DRW-1 MUST spread a view that is larger than the paper over several pages with 10 mm of overlap and alignment marks.
C8: A-ELEC-1 MUST put the number of unmade connections on the sheet when there are any, and leave out lists that are empty.
V1: The night light's sheet has the order J1, U1, R1, R2, D1, S1, LDR1, and lists 12 holes of 0.9 mm and 30 of 1.0 mm.
<!-- file: TC-1.md -->
---
id: TC-1
title: Night light lists (S9 step 11)
verifies: [C3, C4, C8]
---

GoogleTest.
Given the finished night light with J1, then the order is J1, U1, R1, R2, D1, S1, LDR1, the jumper list has J1 with 0.3 in and 7.62 mm, the drill list has 12 × 0.9 mm and 30 × 1.0 mm, the parts list has 220 Ω and 10 kΩ once each, and there is no strip-cut list and no note on open connections.
Given a stripboard with cuts at strip 3 hole 10 and strip 5 hole 12, then both are listed; with 2 unmade connections the sheet says 2.
<!-- file: TC-2.md -->
---
id: TC-2
title: Views and scale
verifies: [C1, C2, C5, C7]
---

GoogleTest.
Given the 70 × 50 mm night light, when the PDF is parsed, then both outlines measure 70.0 × 50.0 ± 0.1 mm, the bar 50.0 ± 0.1 mm, a pad 10 mm from the left edge in the top view is 10 mm from the right edge in the underside view, and the text is not mirrored.
Given a 300 × 200 mm board on A4, then each view covers more than one page and neighbouring pages share 10 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Print on screen
verifies: [C6]
---

Qt Test.
Given the Build sheet screen, when Print at 1:1 is clicked, then the print job has a scale of 100% and no fitting, for Letter and for A4.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Measure the paper
verifies: [C1, C5, C6]
---

Manual, on a printer at the space.
Given the printed night light sheet, then the bar measures 50 mm and the board's long side 70 mm, each within 0.2 mm, and the milled board laid on the top view matches its pads.
<!-- file: prose.md -->
**Requirement.** Every milled board and proto board can be printed as a build sheet. It shows the board at true size twice: the top with its parts, and the underside mirrored left to right, as it looks while soldering. Names on the mirrored side stay readable.

Next to the views are the lists:

- **Assembly order**: jumpers first, then sockets, resistors, diodes and LEDs, switches, sensors, and then everything else from low to high. For the night light: J1, U1, R1, R2, D1, S1, LDR1.
- **Jumpers and wires** with length in inches and millimetres, and colour.
- **Strip cuts**, on stripboard.
- **Drill sizes**: for the night light 12 holes of 0.9 mm (parts and jumper) and 30 of 1.0 mm (headers).
- **Parts to buy**.

The sheet prints at 100% on Letter or A4 and can be saved as a PDF. A 50 mm bar lets the member check the printer. A board larger than the paper is spread over pages with overlap marks. If connections are still open, the sheet says how many. Empty lists are left out.

**Rationale.** A printed underside stops a member from soldering the wrong pad, and the jumper list shows beforehand whether the wire is in stock (SRC-21#p13, SRC-21#p16). "Low parts first" alone would put the tall sockets late, but the tutorial fits U1 second; the order by class gives the tutorial's result. Overlap and bar size are assumed.

**Verification.** Core tests compare the lists and measure the PDF. A shell test does step 11 of the tutorial, and one printout is measured by hand.
