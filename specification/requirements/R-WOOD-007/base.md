---
id: R-WOOD-007
title: Point out parts that a joint made longer
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 7
source: [F-WOOD-3.C3, F-WOOD-3.AC3]
constrained_by: [A-EVAL-1, A-UI-1, A-WOOD-1]
design: [SCR-WOOD-03.E5, SCR-WOOD-03.A1, SCR-WOOD-08.E2]
requires: [R-WOOD-006]
hash: eb7b0a2c53fe
pins: [specification@0.19.16]
---

C1: A-EVAL-1 MUST report with each joint the parts whose length changed, the amount at each end, and whether it is a tenon or goes into a groove.
C2: A-UI-1 MUST highlight those parts after the joint is made, and say "8 joints · 4 parts got longer", until the next action.
C3: A-WOOD-1 MUST write a note on the part's row in the cut list: "+1 in tenon" for one end and "+1 in tenon, 2 ends" for two equal ones, and the same with "in dado" or "in rabbet".
C4: A-WOOD-1 MUST give in the row the full length to cut, with the tenons included.
V1: The report, the highlight and the note agree with the parts' lengths.
<!-- file: TC-1.md -->
---
id: TC-1
title: Notes and lengths
verifies: [C1, C3, C4]
---

GoogleTest.

**Given** the frame of R-WOOD-006.TC-1, and a shelf with a dado at one end only,
**when** the cut list is made,
**then** the long aprons read 39 1/2 and "+1 in tenon, 2 ends", and the shelf is 1/4 longer with "+1/4 in dado".
<!-- file: TC-2.md -->
---
id: TC-2
title: Highlight until the next action
verifies: [C2]
---

Qt Test.

**Given** the same frame,
**when** the joints are made, and then empty space is clicked,
**then** four aprons are highlighted with "8 joints · 4 parts got longer", and after the click none are.
<!-- file: prose.md -->
**Requirement.** When a joint makes a part longer, the part is highlighted and the panel says, for example, "8 joints · 4 parts got longer". The part's row in the cut list shows the full length to cut, and a note that says why: "+1 in tenon, 2 ends" for an apron with a tenon at each end, or "+1/4 in dado".

**Rationale.** Members did not notice that tenons had changed their cut list (UF-49, SRC-26#p20). The sources write only "+1 in tenon"; the words "2 ends" are added because an apron with two tenons grows by 2 in.

**Verification.** GoogleTest for the notes, Qt Test for the highlight.
