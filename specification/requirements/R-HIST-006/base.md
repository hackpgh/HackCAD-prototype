---
id: R-HIST-006
title: Repair a lost or likely reference
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 6
requires: [R-HIST-003, R-HIST-005]
source: [F-HIST-2.AC3, F-HIST-2.AC4, F-HIST-2.AC5, F-HIST-2.AC7]
constrained_by: [A-NAME-1, A-EVAL-1, A-DOC-1, A-FILE-1, A-UI-1, M-FEAT-1, M-SKT-1]
design: [DLG-MODEL-01.E7, DLG-MODEL-01.E8, DLG-MODEL-01.E9, DLG-MODEL-01.I2, DLG-MODEL-01.S2, DLG-MODEL-01.S3, DLG-MODEL-01.S4, DLG-MODEL-01.S5]
hash: 1c7579fb7e83
pins: [specification@0.10.1]
---

C1: A-EVAL-1 MUST set a step with at least one lost reference to failed, and MUST NOT build it with its remaining references.
C2: A-EVAL-1 MUST keep a sketch whose face is lost on its last known plane, with all its geometry, in state check, and build the steps that use it.
C3: A-NAME-1 MUST describe each lost or likely reference in words: its kind, its neighbours and the step that made it.
C4: A-DOC-1 MUST offer a command that replaces a reference by a picked element, one that confirms a likely match, and one that removes the reference from a step that takes several.
C5: A-DOC-1 MUST refuse an element of the wrong kind, and one that does not exist in the part just before the step.
C6: A-DOC-1 MUST store the name and the fingerprint of the new element, rebuild from the repaired step, and make the whole repair one undo step.
C7: A-DOC-1 MUST allow a step to be deleted although later steps use it, after naming those steps; their references then follow R-HIST-005.
C8: A-FILE-1 MUST save references that are likely or lost with their stored name and fingerprint, so that they have the same state after reopening.
C9: A-UI-1 MUST show the part as it is just before the step while the member picks, accept only the kind needed, and outline the first candidate in amber.
C10: A-UI-1 MUST show "Nothing similar was found · click an edge in the model" (or "a face", "a corner") when there is no candidate.
V1: A fillet that lost its edge is repaired by each of the three commands and by undo.
<!-- file: TC-1.md -->
---
id: TC-1
title: Not built in part
verifies: [C1, C3]
---

GoogleTest.

**Given** a plate with one fillet step on all four vertical edges.

**When** line-3 is deleted and the outline is closed as a triangle, so that two of the edges no longer exist and nothing reaches the limit for a likely match.

**Then** the fillet is failed with code lost_reference, no edge is rounded in the new result, and the two missing edges are described with their faces and "Extrude 1".
<!-- file: TC-2.md -->
---
id: TC-2
title: A sketch keeps its plane
verifies: [C2]
---

GoogleTest.

**Given** a block with a step on top of it; a sketch on the top face of that step with a 10 mm circle, cut 5 mm deep.

**When** the upper step is deleted.

**Then** the sketch still has its circle and its old plane at the old height, and is in state check; the cut step is evaluated and not reported as a lost reference.
<!-- file: TC-3.md -->
---
id: TC-3
title: Replace, confirm, remove
verifies: [C4, C5, C6]
---

GoogleTest.

**Given** the plate of R-HIST-005.TC-4 (a), where the fillet has lost its edge, and the one of TC-3, where the match is likely.

**When** a face is offered as replacement; then an edge made by a later step; then the edge made by line-9; the likely match is confirmed; undo is called once for each successful command.

**Then** the first two are refused with the reasons "needs an edge" and "made by a later step". The third builds the fillet and all later steps. The confirmed reference now contains line-9 and its state is found. Each undo restores the state before its command exactly.
<!-- file: TC-4.md -->
---
id: TC-4
title: Delete a step that others use
verifies: [C7]
---

GoogleTest.

**Given** Extrude 1, Extrude 2 (joined block), Fillet 3 on an edge of the block, Hole 4 in Extrude 1.

**When** deletion of Extrude 2 is requested and confirmed, then undone.

**Then** the request names Fillet 3 only. After it, Fillet 3 is failed and Hole 4 is not built. After the undo all steps are built.
<!-- file: TC-5.md -->
---
id: TC-5
title: Saved as broken
verifies: [C8]
---

GoogleTest.

**Given** a document with a likely reference (a line drawn again) and a lost one (its maker is suppressed).

**When** it is saved, reopened and evaluated.

**Then** the same references are likely and lost, with the same candidate, score and reason. After the suppressed step is switched on, the lost one is found and the likely one is still likely.
<!-- file: TC-6.md -->
---
id: TC-6
title: Repair card
verifies: [C9, C10]
---

Qt Test.

**Given** the part of TC-3 with a lost edge, and a second part where no candidate reaches 0.40.

**When** Fix is clicked on the red step, "Use this one" is clicked; in the second part Fix is clicked.

**Then** during picking the fillet and later steps are not drawn, faces do not highlight, and the candidate has an amber outline. After the click the step is built, its red mark is gone and the card closes. The second card reads "Nothing similar was found · click an edge in the model" and has no "Use this one".
<!-- file: prose.md -->
**Requirement.** A step that misses a face, edge or corner is not built, not even partly: rounding seven of eight edges without a word would be a silent change. The card on the step lists each missing item in words, for example "Edge between Top face and Side 3 · was made by Extrude 1", and highlights the closest match. There is one exception. A sketch whose face has gone is kept on its last known plane with everything in it, is marked "check", and the steps built on it still work, so nothing the member drew is at risk.

The member can use the closest match, pick another element, or remove the item from a step that takes several. For a likely match the member can confirm it or pick another. While picking, the viewport shows the part as it is just before the failed step, since only those elements can be used, and it accepts only the kind that is needed. If nothing similar exists, the card says so and asks for a click.

A repair stores the new name and description, rebuilds from that step, and is one undo step. Deleting a step that others use is allowed after HackCAD has named those steps; their references then become likely or lost like any other. Lost and likely references are saved with the project and look the same after reopening.

**Rationale.** The sources ask for a repair that re-picks a lost reference with the closest match highlighted (SRC-16#p14, SRC-15#p61) and for a sketch that is flagged, not deleted, when its face disappears (SRC-15#p45). Keeping the sketch usable on its last plane follows from that and is marked, never silent.

**Verification.** A part is broken on purpose and repaired in each way; the file is saved and reopened in the broken state.
