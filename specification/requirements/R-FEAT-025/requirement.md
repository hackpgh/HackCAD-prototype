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
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST open a section across the gap when a fit is chosen, scaled so that the gap is at least 20 px wide, with the gap and the scale as text.
C2: A-EVAL-1 MUST make a test piece for a fit as a separate project part: a ring 5 mm high with a 3 mm wall for a round part, and a 5 mm high frame for another shape.
C3: A-EVAL-1 MUST make five test pieces, at the current gap and at 0.05 and 0.10 mm less and more, each with its value engraved.
C4: A-PROF-1 MUST save the value the member picks to the printer, marked "Test fit" with the date, and A-PRM-1 MUST update every use of that fit in the open project.
C5: A-UI-1 MUST offer "Save for this project only" when the printer's profile is shared and the member may not change it.
C6: A-UI-1 MUST say in the hint bar how many places were updated.
V1: A test ring set is measured, one value is saved, and the project is checked.
