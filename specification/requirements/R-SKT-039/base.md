---
id: R-SKT-039
title: Use a sketch again as an independent copy
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 39
source: [F-SKT-10.C2, F-SKT-10.AC2]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-038, R-SKT-005]
design: [SCR-SKETCH-06.E5, SCR-SKETCH-06.E6, SCR-SKETCH-06.I3]
hash: 3d04487e1330
pins: [specification@0.20.9]
---

C1: A-DOC-1 MUST create on Use here ▸ Copy a new sketch with the source's geometry, constraints and dimensions, attached to the picked face.
C2: A-UI-1 MUST let the member pick the anchor of the copy: its origin, a named point of it, or the centre of one of its circles or of its outline.
C3: A-UI-1 MUST show the copy as a ghost that follows the pointer by its anchor and snaps to points, edges and centres of the face.
C4: A-UI-1 MUST turn the ghost by 90° anticlockwise on Rotate 90° or R, and mirror it left to right on Mirror or M, as often as they are pressed.
C5: A-DOC-1 MUST store the placement as face, anchor, position, rotation in steps of 90° and mirroring, so that it can be changed later.
C6: A-DOC-1 MUST NOT change the copy when the source changes, nor the source when the copy does.
C7: A-DOC-1 MUST note in the copy which sketch it came from.
C8: A-DOC-1 MUST replace projected geometry in the copy by ordinary geometry locked in its place, and keep parameter names in its dimensions.
C9: A-DOC-1 MUST create nothing on Esc, and record a finished placement as one undo step.
V1: A copied sketch is placed turned and mirrored; its coordinates are compared, and then each side is edited.
<!-- file: TC-1.md -->
---
id: TC-1
title: Turned and mirrored
verifies: [C1, C2, C3, C4]
---

Framework: Qt Test.

**Given** a sketch with holes at (0,0), (31,0) and (0,10), a 100 × 100 face with its origin at its centre, and the first hole as anchor.

**When** Use here ▸ Copy, the face is clicked, R is pressed once and M once, the pointer goes to the face's centre, and Enter is pressed.

**Then** the new sketch on that face has holes at (0,0), (0,31) and (10,0).
<!-- file: TC-2.md -->
---
id: TC-2
title: Independent
verifies: [C6, C7]
---

Framework: GoogleTest.

**Given** the copy and its source.

**When** the source's spacing becomes 40, and then one hole of the copy is deleted.

**Then** the copy keeps 31 and the source has three holes; the copy's note names the source.
<!-- file: TC-3.md -->
---
id: TC-3
title: Change the placement
verifies: [C5]
---

Framework: GoogleTest.

**Given** the placed copy.

**When** its rotation is set to 180° and its position to (10, −5), and the file is saved and reopened.

**Then** the holes are where the new placement puts them, and the stored placement has the five fields.
<!-- file: TC-4.md -->
---
id: TC-4
title: Parameters and projected lines
verifies: [C8]
---

Framework: GoogleTest.

**Given** a source with a dimension =hole_d and a projected edge.

**When** it is copied.

**Then** the copy's dimension still reads hole_d, and the projected edge is an ordinary locked line.
<!-- file: TC-5.md -->
---
id: TC-5
title: Cancel
verifies: [C9]
---

Framework: Qt Test.

**Given** a ghost being placed.

**When** Esc is pressed; then a placement is finished and undo is pressed once.

**Then** the number of sketches is the same as before each time.
<!-- file: prose.md -->
**Requirement.** Choose Use here ▸ Copy on a sketch's card and place it like a library part: click a face, pick an anchor (its origin, a named point or a centre), and move it. It snaps to points, edges and centres. Rotate 90° (R) turns it anticlockwise, Mirror (M) flips it left to right, Enter accepts and Esc cancels. The placement can be changed later in the same way.

The copy has its own lines, rules and sizes. Changing one does not affect the other, and a note records where it came from. Sizes that use a parameter still use it. Lines that were projected in the source become ordinary lines, locked in place, because the copy sits somewhere else.

**Rationale.** SRC-28 gives the reason for placing by face and anchor: in other programs members struggle to move a copied sketch. How projected lines and parameters are treated is assumed; the sources do not say.

**Verification.** A copied sketch is placed turned and mirrored; its coordinates are compared, and then each side is edited.

- TC-1 (Qt Test): Turned and mirrored.
- TC-2 (GoogleTest): Independent.
- TC-3 (GoogleTest): Change the placement.
- TC-4 (GoogleTest): Parameters and projected lines.
- TC-5 (Qt Test): Cancel.
