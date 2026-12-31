---
id: R-ELEC-024
title: Mounting plate for several modules
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 24
source: [F-ELEC-9.C3, F-ELEC-9.AC1, F-ELEC-9.AC2, SRC-27#p19]
requires: [R-ELEC-023]
constrained_by: [A-EVAL-1, A-ELEC-1, A-UI-1]
design: [DLG-ELEC-06.E1, DLG-ELEC-06.E2, DLG-ELEC-06.E3, DLG-ELEC-06.E4, DLG-ELEC-06.E5, DLG-ELEC-06.S1, DLG-ELEC-06.S3, DLG-ELEC-06.I1, DLG-ELEC-06.I2, DLG-ELEC-06.A1]
hash: 3527c510025f
pins: [specification@0.21.4]
---

C1: A-EVAL-1 MUST build from two or more selected modules, or one, a plate with one standoff centred under each mounting hole, with the module's hole size and the chosen fixing (heat-set insert or screw into plastic).
C2: A-ELEC-1 MUST move modules that are closer than the spacing (2 mm to start) apart along the axis of the smaller overlap until every pair is at least that far apart, moving each as little as possible and keeping their order.
C3: A-EVAL-1 MUST size a plate set to Fit to modules as the outline of all modules plus 3 mm on each side, with a thickness of 3 mm and standoffs 5 mm high unless changed.
C4: A-ELEC-1 MUST refuse a typed plate that does not hold the modules, with the smallest size that does.
C5: A-EVAL-1 MUST keep the standoffs under the holes when a module is moved, and grow a Fit to modules plate with it.
C6: A-EVAL-1 MUST give the plate the fabrication process print and offer it to Enclosure like a board, with the ports and warm parts of all its modules.
V1: Four modules with four holes each give one plate with 16 standoffs and at least 2 mm between every two modules.
<!-- file: TC-1.md -->
---
id: TC-1
title: Plate, standoffs and spacing
verifies: [C1, C2, C3, C6]
---

GoogleTest.
Given two test modules of 30 × 20 mm with 4 holes each, side by side with 0.5 mm between them, when a plate is made, then they are 2.00 mm apart, each has moved 0.75 mm, the plate is 68 × 26 × 3 mm, has 8 standoffs of 5 mm and the process print.
Given three modules in a row that overlap, then every pair is at least 2 mm apart and their left-to-right order is the same.
<!-- file: TC-2.md -->
---
id: TC-2
title: Moving and typing a size
verifies: [C4, C5]
---

GoogleTest.
Given that plate, when one module is moved 10 mm away, then its standoffs are still under its holes and the plate is 78 mm long.
When the size is typed as 50 × 26 mm, then it is refused with 68 × 26 mm as the smallest (for the first arrangement).
<!-- file: TC-3.md -->
---
id: TC-3
title: The slider's plate (S2 step 18)
verifies: [C1, C2]
---

Qt Test.
Given a project with the Electronics tool set, when an ESP32 DevKit, two TMC2209 drivers and a buck converter are dragged in and Mounting plate is clicked, then the dialog shows 4 modules and the standoff count equals the sum of their holes (16 with the built-in library), and after OK the tree shows Mounting plate with the print chip.
<!-- file: prose.md -->
**Requirement.** Mounting plate takes the modules in the view and builds one printed plate for them. Under every mounting hole stands a standoff, made for a heat-set insert or for a screw straight into the plastic. Four modules with four holes each give 16 standoffs.

Modules that are too close move apart until there is 2 mm between every two, moving as little as possible. The plate fits the modules with 3 mm to spare on each side and is 3 mm thick with 5 mm standoffs; all of these can be changed. A typed size that is too small is refused with the size needed.

Moving a module later moves its standoffs, and a fitted plate grows with it. The plate has the print chip, and Enclosure accepts it like a board.

**Rationale.** A plate gives modules the role of a board, so the same case tool works for both (SRC-27#p21). The slider's plate is 74 × 66 mm with its own modules; that size depends on library dimensions, so the tests use modules of known size. The margins and heights are assumed, the 2 mm spacing is not.

**Verification.** Core tests use test modules of known size. A shell test does step 18 of the camera slider.
