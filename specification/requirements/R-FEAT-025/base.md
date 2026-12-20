---
id: R-FEAT-025
title: Show the gap and test a fit before the long print
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 25
requires: [R-FEAT-023]
source: [F-FEAT-8.AC3, F-FEAT-8.AC4, F-FEAT-8.C4, F-FEAT-8.C5]
constrained_by: [A-UI-1, A-REND-1, A-EVAL-1, A-PROF-1, A-PRM-1]
design: [SCR-MODEL-09.E4, SCR-MODEL-09.E5, SCR-MODEL-09.E6, SCR-MODEL-09.S3, SCR-MODEL-09.I2, SCR-MODEL-09.A1]
hash: 6b9bbd151908
pins: [specification@0.19.8]
---

C1: A-UI-1 MUST open a section across the gap when a fit is chosen, scaled so that the gap is at least 20 px wide, with the gap and the scale as text.
C2: A-EVAL-1 MUST make a test piece for a fit as a separate project part: a ring 5 mm high with a 3 mm wall for a round part, and a 5 mm high frame for another shape.
C3: A-EVAL-1 MUST make five test pieces, at the current gap and at 0.05 and 0.10 mm less and more, each with its value engraved.
C4: A-PROF-1 MUST save the value the member picks to the printer, marked "Test fit" with the date, and A-PRM-1 MUST update every use of that fit in the open project.
C5: A-UI-1 MUST offer "Save for this project only" when the printer's profile is shared and the member may not change it.
C6: A-UI-1 MUST say in the hint bar how many places were updated.
V1: A test ring set is measured, one value is saved, and the project is checked.
<!-- file: TC-1.md -->
---
id: TC-1
title: Gap picture
verifies: [C1]
---

Qt Test.

**Given** the bin's foot in its cell.

**When** Clearance is chosen.

**Then** the section opens by itself, the gap is at least 20 px wide, and "0.25 mm" and the scale are readable as text.
<!-- file: TC-2.md -->
---
id: TC-2
title: Test rings
verifies: [C2, C3]
---

GoogleTest.

**Given** the Ø22 bearing with Press (0.05).

**When** Test fit is clicked.

**Then** there are five rings, 5 mm high, with bores of 21.85, 21.90, 21.95, 22.00 and 22.05 mm and those values engraved; the parts of the project are unchanged.
<!-- file: TC-3.md -->
---
id: TC-3
title: Save the result
verifies: [C4, C6]
---

Qt Test.

**Given** printer.slip = 0.2 and six uses of Slip in the project.

**When** the piece marked 0.25 is picked.

**Then** the profile has 0.25, "Test fit" and today's date; all six openings have grown; the hint bar says "6 places updated".
<!-- file: TC-4.md -->
---
id: TC-4
title: Shared printer
verifies: [C5]
---

Qt Test.

**Given** a printer profile from the space library that the member may not change.

**When** a piece is picked and "Save for this project only" clicked.

**Then** the project uses the new value, the shared profile is unchanged, and a new project gets the old value.
<!-- file: prose.md -->
**Requirement.** Choosing a fit opens an enlarged section of the gap with its size and scale, for example "0.25 mm · 40 : 1". Test fit makes a set of five small pieces for a quick print: the current gap and 0.05 and 0.10 mm less and more, each with its value engraved. For a round part they are rings 5 mm high with a 3 mm wall, otherwise low frames with the same opening (number, steps and sizes are assumed). The member clicks the one that fitted. That value is saved with the printer and its date, and every place in the project that uses the fit is updated: "6 places updated". If the printer is shared and may not be changed, the value is saved for this project only.

**Rationale.** A gap of a quarter of a millimetre cannot be seen on the model, and a failed eight-hour print is an expensive test (SRC-25#p7, SRC-27#p15).

**Verification.** Measurements of the pieces and the stored value.
