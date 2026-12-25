---
id: R-DRW-008
title: Hole table
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 8
source: [F-DRW-3.C1, F-DRW-3.C2, F-DRW-3.AC1, F-DRW-3.AC2]
constrained_by: [A-DRW-1, M-DRW-1]
design: [SCR-DRAW-01.E6, SCR-DRAW-01.I7]
requires: [R-DRW-003]
hash: 69b7c00d1e49
pins: [specification@0.20.18]
---

C1: A-DRW-1 MUST list every hole whose axis is perpendicular to the chosen view and that opens towards the viewer, one row per hole, with the columns Hole, X, Y, Size and Depth.
C2: A-DRW-1 MUST tag holes with a letter for each distinct size and type and a number within it (A1, A2, B1), ordered by size from small to large, then from left to right and bottom to top.
C3: A-DRW-1 MUST measure X and Y from the lower left corner of the part's outline in that view, or from a point the member picks, and mark that point as 0,0 on the view.
C4: A-DRW-1 MUST write "THRU" as the depth of a through hole and the depth of the full diameter for a blind one.
C5: A-DRW-1 MUST place each tag beside its hole without covering another tag or a visible edge.
C6: A-DRW-1 MUST update rows, tags and positions after a rebuild and keep the tags of holes that did not change size or type.
C7: A-DRW-1 MUST give "No holes face this view" and place nothing when there are none.
V1: The table of a known plate has the right rows, tags and coordinates before and after edits.
<!-- file: TC-1.md -->
---
id: TC-1
title: A plate with six holes
verifies: [C1, C2, C3, C4]
---

GoogleTest, millimetre document.

**Given** a 100 × 60 × 10 plate with through holes tapped M5 at (10, 10), (90, 10), (10, 50), (90, 50), two Ø6.6 counterbored holes at (40, 30) and (60, 30), and one hole in a side face,
**when** the table is made for the top view,
**then** it has six rows: A1 (10, 10), A2 (10, 50), A3 (90, 10), A4 (90, 50) M5×0.8 THRU, and B1 (40, 30), B2 (60, 30).
<!-- file: TC-2.md -->
---
id: TC-2
title: Edits
verifies: [C5, C6]
---

GoogleTest.

**Given** that table,
**when** the hole at (90, 50) moves to (80, 50) and the hole at (10, 10) becomes M6,
**then** A4 reads (80, 50); A2, A3, B1 and B2 are unchanged; the M6 hole has a new letter; and no tag box covers another.
<!-- file: TC-3.md -->
---
id: TC-3
title: No holes
verifies: [C7]
---

Qt Test.

**Given** the front view of a plain block,
**when** Hole table is clicked,
**then** "No holes face this view" is shown and the sheet is unchanged.
<!-- file: prose.md -->
**Requirement.** The hole table lists every hole that opens towards the chosen view: its tag, X and Y, size and depth. Holes of the same size and type share a letter and are numbered, A1, A2, B1, from the smallest size up, then left to right and bottom to top. X and Y are measured from the lower left corner of the part, or another point the member picks; that point is marked 0,0. A hole right through says THRU. Tags stand beside their holes. When a hole moves or changes, its row follows; unchanged holes keep their tags, so notes made in the shop stay valid. A view without holes gets a message.

**Rationale.** MC-3 asks for an automatic hole table (SRC-15#p20). Tag order and columns are assumed.

**Verification.** GoogleTest on a plate with known holes.
