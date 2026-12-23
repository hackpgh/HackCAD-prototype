---
id: R-PRM-015
title: See a variant, or all of them
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 15
source: [F-PRM-3.C2, F-PRM-3.C3, F-PRM-3.AC1, F-PRM-3.AC2]
constrained_by: [A-DOC-1, A-EVAL-1, A-REND-1, A-UI-1]
requires: [R-PRM-014]
design: [SCR-PARAM-03.E4, SCR-PARAM-03.E5, SCR-PARAM-03.S3, SCR-PARAM-03.S4, SCR-PARAM-03.I2]
hash: 9a3f54ac22ec
pins: [specification@0.20.9]
---

C1: A-DOC-1 MUST set the varied parameters to a variant's values when its row is clicked, as one undo step.
C2: A-REND-1 MUST animate the model to the new sizes within 400 ms, and cut to them when the OS asks for reduced motion.
C3: A-UI-1 MUST highlight the row whose values the model has at present, and none when no row matches.
C4: A-REND-1 MUST draw for each row a thumbnail of the variant in the fixed three-quarter view of the history pictures, at 160 × 110 px.
C5: A-EVAL-1 MUST build the variants for thumbnails and for Show all in the background, so that editing is never blocked, and reuse a variant's result while its values and the features are unchanged.
C6: A-REND-1 MUST show on Show all every variant side by side with its name, at least 10% of the widest one apart.
C7: A-UI-1 MUST mark each row with a green tick when the variant builds without errors, and otherwise with a red warning and the first reason.
C8: A-UI-1 MUST keep the other variants on show when one fails, and show the failed one's last good steps in red.
V1: The four bins are clicked and shown together, one of them made to fail, and the states are read.
<!-- file: TC-1.md -->
---
id: TC-1
title: Click a row
verifies: [C1, C3]
---

Framework: Qt Test.

**Given** the four bins, with the model at 2 × 1 × 3.

**When** Tools is clicked; units_h is set to 5 by hand; undo is pressed twice.

**Then** the model is 3 × 2 × 6 and Tools is highlighted; then no row is; then the model is back at 2 × 1 × 3 with Bits highlighted.
<!-- file: TC-2.md -->
---
id: TC-2
title: Pictures and movement
verifies: [C2, C4]
---

Framework: Qt Test.

**Given** the table with the reduced-motion setting off and then on.

**When** Drivers is clicked each time.

**Then** the last camera and size change ends within 400 ms, and in one frame; each row has a 160 × 110 picture.
<!-- file: TC-3.md -->
---
id: TC-3
title: Show all
verifies: [C5, C6, C7]
---

Framework: Qt Test.

**Given** the four bins.

**When** Show all is clicked, and a sketch dimension is edited while they are being built.

**Then** four named bodies stand apart by at least 12.55 mm, all rows have a tick, and the edit was accepted before the last variant was ready.
<!-- file: TC-4.md -->
---
id: TC-4
title: One that fails
verifies: [C7, C8]
---

Framework: Qt Test.

**Given** the table with a fifth row in which wall = 25.

**When** Show all is clicked.

**Then** that row has a red warning with the shell's error, and the other four are shown with ticks.
<!-- file: TC-5.md -->
---
id: TC-5
title: Only what changed
verifies: [C5]
---

Framework: GoogleTest.

**Given** the built variants.

**When** the value of units_h in Drivers changes.

**Then** one variant is built again and one thumbnail drawn.
<!-- file: prose.md -->
**Requirement.** Click a row and the model moves to that variant's sizes, within 400 ms, or at once with reduced motion. This sets the parameters and is one undo step. The row that matches the model is highlighted. If a value is then changed by hand, no row is.

Every row has a small picture of its variant, in the same three-quarter view as the history. Show all puts all variants next to each other in the viewport with their names, at least a tenth of the widest one apart. Each row gets a green tick, or a red warning with the reason, such as "Divider 2 runs into a magnet hole". One that fails does not hold up the others. All of this is worked out in the background.

The time, the picture size and the spacing are assumed.

**Rationale.** SRC-25 step 13: "a size that works at 2 × 1 might fail at 3 × 2". Seeing them all before printing is the point of the table. UF-69 asks for the pictures and the movement.

**Verification.** The four bins are clicked and shown together, one of them made to fail, and the states are read.

- TC-1 (Qt Test): Click a row.
- TC-2 (Qt Test): Pictures and movement.
- TC-3 (Qt Test): Show all.
- TC-4 (Qt Test): One that fails.
- TC-5 (GoogleTest): Only what changed.
