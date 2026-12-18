---
id: R-FEAT-018
title: Repeat steps or bodies in a line, a circle or along a path
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 18
requires: [R-HIST-004, R-FEAT-009]
source: [F-FEAT-6.AC1, F-FEAT-6.AC2, F-FEAT-6.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, A-PRM-1, M-FEAT-1]
design: [SCR-MODEL-11.E1, SCR-MODEL-11.E2, SCR-MODEL-11.E3, SCR-MODEL-11.E4, SCR-MODEL-11.E5, SCR-MODEL-11.E6, SCR-MODEL-11.E7, SCR-MODEL-11.S1, SCR-MODEL-11.S2, SCR-MODEL-11.S3, SCR-MODEL-11.S4, SCR-MODEL-11.I2]
hash: 994b0263a7df
pins: [specification@0.12.6]
---

C1: A-EVAL-1 MUST repeat the picked steps or bodies linearly in one or two directions, around an axis, or along a path, where the count includes the original.
C2: A-EVAL-1 MUST accept whole counts from 0 to 1,000 per direction and at most 10,000 copies in all, and return an error for other values.
C3: A-EVAL-1 MUST give a valid empty result for count 0, which removes the original from the result as well, and only the original for count 1.
C4: A-EVAL-1 MUST compute the gap (length − count × item size) ÷ (count + 1) with Fit evenly, and place the items with that gap between them and at both ends.
C5: A-EVAL-1 MUST spread a full circle by 360° ÷ count, and a part circle so that the first and last copy lie at its ends.
C6: A-EVAL-1 MUST unite copies of bodies that touch into one body with Merge, and keep bodies that do not touch separate with a notice.
C7: A-EVAL-1 MUST skip the copies that the member has switched off, and keep the positions of the others.
C8: A-EVAL-1 MUST build the other copies of a step when some do not touch the body, and report how many do not.
V1: The baseplate and the divider of the bin are built with changing counts.
<!-- file: TC-1.md -->
---
id: TC-1
title: Baseplate
verifies: [C1, C6]
---

GoogleTest.

**Given** a 42 × 42 × 5 mm cell, plate_x = 3, plate_y = 2, grid = 42.

**When** the body is repeated with Merge; then plate_x becomes 4; then the spacing becomes 50.

**Then** there is one body of 126 × 84 mm, then of 168 × 84 mm; with 50 mm there are 8 bodies and the notice "These bodies do not touch, so they stay separate".
<!-- file: TC-2.md -->
---
id: TC-2
title: Dividers
verifies: [C3, C4]
---

GoogleTest.

**Given** a bin 81.1 mm wide inside and a 1.2 mm divider.

**When** Fit evenly is used with dividers = 1, 2 and 0.

**Then** the compartments are 39.95 mm wide, then three of 26.233 mm (± 0.001), then one of 81.1 mm with the step built and no error.
<!-- file: TC-3.md -->
---
id: TC-3
title: Circles
verifies: [C1, C5]
---

GoogleTest.

**Given** a Ø6 hole 69.85 mm from an axis.

**When** it is repeated 4 times over 360°, 4 times over 90°, and 5 times along a 100 mm line as a path.

**Then** the angles are 0, 90, 180, 270°, then 0, 30, 60, 90°; on the path the holes are 25 mm apart.
<!-- file: TC-4.md -->
---
id: TC-4
title: Limits, misses and skipped copies
verifies: [C2, C7, C8]
---

GoogleTest.

**Given** a 100 mm long plate with a hole 10 mm from its end.

**When** the hole is repeated 6 times at 20 mm; copy 3 is switched off; then the count becomes 2.5, −1 and 1,001.

**Then** five holes are made and one copy is reported as missing the body; then four, with the others in place; the last three counts give code bad_count.
<!-- file: TC-5.md -->
---
id: TC-5
title: The original leads
verifies: [C1]
---

GoogleTest.

**Given** the holes of TC-3, first case.

**When** the original becomes Ø7.

**Then** all four holes are Ø7.
<!-- file: prose.md -->
**Requirement.** Steps or whole bodies are repeated in one or two directions, around an axis, or along a path. The count includes the original and may be a parameter. A count of 1 leaves the original alone; a count of 0 leaves nothing, and the step stays in the history as "0 copies". Counts go up to 1,000 per direction and 10,000 in all (assumed). With "Fit evenly" the items are spread over a length with the same gap between them and at both ends. A full circle is divided equally; on a part circle the first and the last copy lie at its ends. Merge joins copies that touch into one body; those that do not touch stay separate, and the member is told. A single copy can be switched off by its dot. If some copies of a hole miss the body, the rest are still made and the number of misses is shown. Copies follow the original.

**Rationale.** Parameter-driven counts make one model serve every size (SRC-25#p6, SRC-25#p11). Zero dividers is a normal choice in a family of bins and must not be an error.

**Verification.** Counts, sizes and volumes.
