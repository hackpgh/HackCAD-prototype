---
id: R-SKT-056
title: A sketch has an origin that the member can set
status: active
version: 0.20.0
rev: 0
page: REQ.SKT
slot: reqs
order: 56
source: [F-SKT-12.C2, F-SKT-12.C3, F-SKT-12.C4, F-SKT-12.C5, F-SKT-12.AC3, F-SKT-12.AC4, F-SKT-12.AC5, F-SKT-12.AC6]
constrained_by: [A-DOC-1, A-EVAL-1, A-UI-1, A-REND-1]
requires: [R-SKT-005, R-SKT-055]
design: [SCR-SKETCH-01.E18, SCR-SKETCH-01.S13, SCR-SKETCH-01.I21, SCR-SKETCH-01.I22, DLG-SKETCH-06.E1, DLG-SKETCH-06.E2, DLG-SKETCH-06.E3, DLG-SKETCH-06.E4, DLG-SKETCH-06.S1, DLG-SKETCH-06.I1, DLG-SKETCH-06.I2, DLG-SKETCH-06.A1]
hash: 89d7fdc4a232
---

C1: A-DOC-1 MUST give every sketch an origin, which is the 0,0 of its plane while none is set: the project's origin for a sketch on an origin plane, the point R-SKT-005 C3 gives for a sketch on a face.
C2: A-DOC-1 MUST store a local origin as a point in the sketch's own axes (M-SKT-1 F12), none while the origin is the plane's own, and keep it through a rebuild after a change of the model that moves or resizes the face, a save and an open, and an undo and a redo.
C3: A-UI-1 MUST set the origin on Set origin here in the right-click menu of a point of the sketch (the point), of the origin mark or of an empty place (the nearest grid crossing), and on Set origin… (DLG-SKETCH-06), which takes the x and y of the origin in the sketch's own axes and the project's units, and refuse a value that is not a number, a parameter or a formula with its reason under the field.
C4: A-UI-1 MUST reset the origin to the plane's own 0,0 on Reset origin, in the menu of the origin mark when it is local and as the Reset button of DLG-SKETCH-06.
C5: A-EVAL-1 MUST NOT move a shape, change the value of a rule or change the attachment when the origin is set or reset, and take each as one undo step.
C6: A-SOLV-1 MUST count from the origin of the sketch at the time of making, and keep it for the rule's life, each rule or dimension made to the origin, so that the rules a sketch already holds, such as Lock position, keep their point when the origin is set.
C7: A-REND-1 MUST draw the origin mark of SCR-SKETCH-01.E18 at the origin, with the letter O beside it when it is local and a smaller cross at the plane's own 0,0 then, and draw the axes of R-SKT-054 C1 through it.
C8: A-UI-1 MUST count from the origin, in the sketch, the coordinates of R-SKT-055 and the dimensions made to the origin, and keep the placement of the sketch in the model, the Sketch x and Sketch y axes of Revolve and the arrows of R-SKT-047 C4 at the plane's own 0,0.
V1: A sketch is given a local origin by each route and reset, rebuilt after its face moves, saved and opened, undone and redone, with rules and dimensions made before and after; shapes, rules, rulers, marks and the model are read after each.
<!-- file: TC-1.md -->
---
id: TC-1
title: The default origin
verifies: [C1]
---

Framework: Qt Test.

**Given** a sketch on the Top plane, one on the Front plane at an offset of 15 mm, and one on the top face of a 40 × 20 × 10 mm box at the origin.

**When** the origin of each is read.

**Then** it is the plane's 0,0 for the first two and the face's centroid (20, 10) of the box for the third, and none is stored as local.
<!-- file: TC-2.md -->
---
id: TC-2
title: Setting and resetting by each route
verifies: [C3, C4, C7]
---

Framework: Qt Test.

**Given** an open sketch with a 100 × 60 mm rectangle whose corner is at 10, 5.

**When** Set origin here is chosen on the corner, then on an empty place near a grid crossing, then Set origin… is used with 10 and 5, with the word abc and with the formula width / 2, and then Reset origin is chosen on the mark and Reset in the dialog.

**Then** each takes effect at once with the mark and the letter O there and a smaller cross at the plane's 0,0, the empty place takes the nearest grid crossing, abc is refused with a reason under the field and the origin does not change, the formula is taken, and both resets bring back the plane's 0,0 and the plain mark.
<!-- file: TC-3.md -->
---
id: TC-3
title: Nothing moves, rules keep their point
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** a sketch with a rectangle locked in place by Lock position, a dimension of 30 mm from a point to the origin, and a free circle.

**When** the origin is set to the rectangle's corner and then reset.

**Then** every shape, the value of every rule and the attachment are the same before, after and after the reset, the lock keeps its point, the dimension keeps its value, one undo takes back each of the two actions, and a dimension made afterwards from a point to the origin counts from the origin set at that time.
<!-- file: TC-4.md -->
---
id: TC-4
title: Rebuild, save, open and undo
verifies: [C2]
---

Framework: Qt Test.

**Given** a sketch on the top face of a box with a local origin at (12, 8) in its axes.

**When** the box is made 10 mm longer, the project is saved, closed and opened, and an undo and a redo are made.

**Then** the origin is at (12, 8) in the sketch's axes in each case and follows the face with the shapes.
<!-- file: TC-5.md -->
---
id: TC-5
title: Measuring from the origin
verifies: [C8]
---

Framework: Qt Test.

**Given** an open sketch with a rectangle and a local origin at its corner, in millimetres.

**When** the rulers, a dimension from the opposite corner to the origin and the Revolve axis list are read, and the sketch is selected outside sketch mode.

**Then** the rulers read 0 at the corner, the dimension reads the rectangle's size, Sketch x and Sketch y of Revolve and the arrows of the selected sketch are at the plane's own 0,0, and the sketch lies where it did in the model.
<!-- file: prose.md -->
**Requirement.** Every sketch has an origin. It starts as the 0,0 of the plane: the project's origin for a sketch on Top, Front or Right, the centroid of the face for a sketch on a face. A member can set a local origin by right-clicking a point, the mark or an empty place, or by typing its x and y; the rulers, the dimensions to the origin and the origin mark then count from it. Reset origin goes back to the plane's own 0,0. The origin is kept with the sketch through rebuilds, saving and opening.

**Setting the origin moves nothing.** No shape moves, no rule or dimension changes its value, and the sketch stays where it lies in the model: a local origin is a reference inside the sketch, not an attachment. Rules made earlier, such as Lock position, keep the point they were made to; a rule made afterwards to the origin counts from the new one. Extrude, the Sketch x and Sketch y axes of Revolve and the arrows of a selected sketch keep the plane's own 0,0.

**Rationale.** Plans are measured from a corner or a centre, not from where the plane puts zero, and every measurement from one common point is easier to read and to check (SRC-43).

**Verification.** See V1.

- TC-1 (Qt Test): The default origin.
- TC-2 (Qt Test): Setting and resetting by each route.
- TC-3 (Qt Test): Nothing moves, rules keep their point.
- TC-4 (Qt Test): Rebuild, save, open and undo.
- TC-5 (Qt Test): Measuring from the origin.
