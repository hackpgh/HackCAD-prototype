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
