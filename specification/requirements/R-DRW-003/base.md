---
id: R-DRW-003
title: Title block and sheets that follow the model
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 3
source: [F-DRW-1.C5, F-DRW-1.AC4, F-DRW-1.AC6]
constrained_by: [A-DRW-1, A-DOC-1, M-DRW-1]
design: [SCR-DRAW-01.E2, SCR-DRAW-01.E3, SCR-DRAW-01.S1, SCR-DRAW-01.S2, SCR-DRAW-01.S4]
requires: [R-DRW-002]
hash: c5836615e4aa
pins: [specification@0.20.9]
---

C1: A-DRW-1 MUST fill the title block with the part name, material, scale, units, general tolerance, the member's name, the date the sheet was last changed, and "Sheet n of m".
C2: A-DRW-1 MUST take the material from the part's stock or material, and leave the cell empty, not guessed, when there is none.
C3: A-DOC-1 MUST store a title-block cell typed by the member as an override that later updates do not change, and restore the automatic value when the cell is cleared.
C4: A-DOC-1 MUST store sheets with their views, scales, positions and annotations in the document, and not their computed lines.
C5: A-DRW-1 MUST update every view of a changed part after the rebuild commits, without blocking the window, and finish within 1 s for a part with 50 features.
C6: A-DRW-1 MUST keep the last good lines of a view when the part fails to rebuild or was deleted, and mark the view with the reason.
V1: The title block and the views match the model after each kind of change, and overrides hold.
<!-- file: TC-1.md -->
---
id: TC-1
title: Automatic cells and overrides
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** a part "Table top" cut from 3/4 in MDF, drawn by "Sam" at 1:4 on the first of two sheets,
**when** the title block is read; then the part is renamed "Router top" after the member typed "MDF, sealed" over the material; then that cell is cleared,
**then** it reads Table top, 3/4 in MDF, 1:4, in, Sam, Sheet 1 of 2; then Router top and MDF, sealed; then 3/4 in MDF. A part without stock has an empty material cell.
<!-- file: TC-2.md -->
---
id: TC-2
title: Views follow the model
verifies: [C4, C5]
---

GoogleTest.

**Given** a saved and reopened sheet of a 50-feature part,
**when** its width changes from 100 to 120,
**then** the document holds no line geometry, the front view is 120 wide, and the update completes within 1 s on the CI reference machine.
<!-- file: TC-3.md -->
---
id: TC-3
title: Failed and deleted parts
verifies: [C6]
---

Qt Test.

**Given** a sheet of a part,
**when** a fillet is made too large so that the rebuild fails, then undone, then the part is deleted,
**then** the views keep their lines each time, with a message while the part is failing and "The part was deleted" at the end, and the window accepts clicks throughout.
<!-- file: prose.md -->
**Requirement.** The title block fills itself in: part name, material, scale, units, general tolerance, the member's name, the date of the last change and "Sheet 1 of 2". The material comes from the part's stock; if unknown, the cell stays empty. A cell the member types over keeps their text until they clear it. The project stores what is on the sheet and where, and works out the lines when needed. After a change to the part, all of its views update in the background, within a second for a 50-feature part. If the part cannot be rebuilt or has been deleted, the sheet keeps its last good picture and says why.

**Rationale.** A drawing that is always true is the point of drawing from a model (SRC-16#p18). The one-second target matches the rebuild budget in SRC-15#p57.

**Verification.** GoogleTest for contents and updates; Qt Test that the window stays responsive.
