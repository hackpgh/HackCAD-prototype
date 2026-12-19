---
id: R-HIST-014
title: List the steps built on an open sketch
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 14
requires: [R-HIST-013, R-HIST-009, R-HIST-010]
source: [F-HIST-4.AC2, F-HIST-4.AC3]
constrained_by: [A-UI-1, A-EVAL-1, A-HELP-1, M-SKT-1, A-DOC-1]
design: [SCR-MODEL-04.E4, SCR-MODEL-04.E5, SCR-MODEL-04.S2, SCR-MODEL-04.S3, SCR-MODEL-04.S6, SCR-MODEL-04.I4]
hash: ecdf0de58e70
pins: [specification@0.12.6]
---

C1: A-UI-1 MUST show a Used by strip under the toolbar while an open sketch feeds at least one later step, with one chip per step that depends on it directly or through other steps, in build order.
C2: A-UI-1 MUST open the panel of a step when its chip is clicked, keep the sketch open behind it, and return to the sketch when the panel closes.
C3: A-UI-1 MUST turn the chip of a failed step red with a triangle and a one-line reason, and the chips of steps not built grey.
C4: A-DOC-1 MUST accept every valid change of the sketch although it makes later steps fail.
C5: A-UI-1 MUST show a spinner on the chips whose steps are being rebuilt.
C6: A-UI-1 MUST end the strip with "+n" when not all chips fit, and list the rest on a click.
V1: A sketch edit that breaks the shell is kept, and the chip carries the reason.
<!-- file: TC-1.md -->
---
id: TC-1
title: The strip and its chips
verifies: [C1, C2]
---

Qt Test.

**Given** Sketch 1, Extrude 1, Fillet 2, Shell 1, and an independent Sketch 2 with Extrude 3.

**When** Sketch 1 is opened and the chip Shell 1 is clicked; the wall is changed and OK clicked.

**Then** the strip reads Extrude 1, Fillet 2, Shell 1 and not Extrude 3; after OK Sketch 1 is still open and the wall has changed.
<!-- file: TC-2.md -->
---
id: TC-2
title: The edit is kept when a step breaks
verifies: [C3, C4, C5]
---

Qt Test.

**Given** the part of TC-1 with a 40 × 30 mm sketch, a fillet of 1 mm and a wall of 4 mm, with Extrude 3 placed after the shell and joined.

**When** the width in the sketch is typed as 6 mm.

**Then** the sketch is 6 mm wide; a spinner is shown on the chips; then Shell 1 is red with the reason, and undo brings the width back to 40 mm and the chip to normal.
<!-- file: TC-3.md -->
---
id: TC-3
title: Many chips
verifies: [C6]
---

Qt Test, window 1280 px wide.

**Given** a sketch used by 20 steps.

**When** it is opened and "+n" is clicked.

**Then** the number of chips shown plus n is 20, and the list contains all 20 in build order.
<!-- file: prose.md -->
**Requirement.** When a sketch that already made something is opened, a strip under the toolbar shows the steps built on it, directly or through other steps, in build order: "Extrude 1 › Fillet 2 › Shell 1". A click on a chip opens that step's panel while the sketch stays open behind it; closing the panel returns to the sketch. If the sketch change makes a step impossible, its chip turns red with a one-line reason such as "wall thicker than the part" and offers Fix. The steps after it turn grey. The sketch change itself is always accepted. A spinner shows which steps are being rebuilt. If there are too many chips, the strip ends in "+3", which opens the full list.

**Rationale.** The path from a sketch to the steps built on it is what members miss most in other tools (SRC-28#p5). Blocking the edit would leave them stuck between two steps that need each other.

**Verification.** A part with a sketch, an extrude, a fillet and a shell is edited until the shell fails.
