---
id: R-FEAT-023
title: Size a hole from the part and a named fit
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 23
requires: [R-FEAT-016]
source: [F-FEAT-8.AC2, F-FEAT-8.AC4, F-FEAT-8.AC5, F-FEAT-8.C2]
constrained_by: [A-PRM-1, A-PROF-1, A-EVAL-1, A-UI-1, M-FEAT-1, A-DOC-1]
design: [SCR-MODEL-09.E1, SCR-MODEL-09.E2, SCR-MODEL-09.E3, SCR-MODEL-09.E7, SCR-MODEL-09.S1, SCR-MODEL-09.S2, SCR-MODEL-09.I1]
hash: 6dee3fb87db2
pins: [specification@0.19.8]
---

C1: A-PRM-1 MUST size a hole, pocket or profile from the part that goes in, enlarged per side by printer.clear for Clearance, printer.run for Running and printer.slip for Slip.
C2: A-PRM-1 MUST size a Press fit as the part's diameter or width minus printer.press.
C3: A-PROF-1 MUST hold printer.run beside the other gaps of a printer, 0.22 mm per side by default.
C4: A-DOC-1 MUST store the name of the fit and the reference to the part, never the resulting number.
C5: A-EVAL-1 MUST rebuild every use of a fit when the part, the printer or a gap changes.
C6: A-PRM-1 MUST use the gaps of the project's machine instead of the printer's for parts made on a machine, and those of the material where the profile has them.
C7: A-PRM-1 MUST use the built-in defaults when no printer is chosen, and A-UI-1 MUST then show "Built-in default · Choose a printer".
C8: A-UI-1 MUST show the part's size, the gap with its name and the resulting size.
V1: A bearing bore and three sliding holes are measured for two printers.
<!-- file: TC-1.md -->
---
id: TC-1
title: The four fits
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** a printer with default gaps, a Ø22 bearing and a Ø8 rod.

**When** the bearing gets Press; the rod gets Clearance, Running and Slip.

**Then** the bore is Ø21.95; the rod's holes are Ø8.5, Ø8.44 and Ø8.4 (± 0.001).
<!-- file: TC-2.md -->
---
id: TC-2
title: Everything follows
verifies: [C4, C5]
---

GoogleTest.

**Given** the press bore and three slip holes in two parts.

**When** the bearing is exchanged for one of Ø26; printer.slip becomes 0.25; the file is searched for the number 21.95.

**Then** the bore is Ø25.95, all three slip holes grow by 0.1 mm in diameter, and the number is not in the file.
<!-- file: TC-3.md -->
---
id: TC-3
title: Machine and no printer
verifies: [C6, C7, C8]
---

GoogleTest and Qt Test.

**Given** an aluminium part on a machine whose profile has a slip gap of 0.05 mm, and a project without a printer.

**When** a Ø10 slip hole is made in each.

**Then** the first is Ø10.1; the second is Ø10.4 and the panel reads "Built-in default · Choose a printer" and "Ø10 + 0.2 per side = Ø10.4".
<!-- file: prose.md -->
**Requirement.** The member picks the part that goes in and how it should feel:

| Fit | Feel | Size of the opening |
|---|---|---|
| Clearance | drops in | part + `printer.clear` per side (0.25 mm) |
| Running | turns freely | part + `printer.run` per side (0.22 mm) |
| Slip | slides by hand | part + `printer.slip` per side (0.2 mm) |
| Press | is pressed in | diameter or width − `printer.press` (0.05 mm) |

The project stores "Press, 608 bearing" and not 21.95, so another bearing, another printer or a tuned gap changes the hole. Parts that are milled or cut use the gaps of the machine, and those of the material if the profile has them. Without a printer the built-in defaults above apply, and the panel says so. The panel always shows the part's size, the gap and the result.

**Rationale.** The right gap belongs to the printer and not to the model (SRC-15#p21, SRC-18#p26). The press value is a difference in diameter, as the tutorial's bearing shows: 22 becomes 21.95 (SRC-27#p15). `printer.run` is named by SRC-18#p26; its default is assumed and lies between Slip and Clearance, the order SRC-18 gives.

**Verification.** Measurements with two printer profiles.
