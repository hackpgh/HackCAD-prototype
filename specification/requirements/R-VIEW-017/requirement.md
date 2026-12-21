---
id: R-VIEW-017
title: Bring a chosen step into view
status: active
version: 0.19.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 17
source: [SRC-42, F-VIEW-1.C12, F-VIEW-1.AC17, F-VIEW-1.AC18]
constrained_by: [A-UI-1, A-REND-1]
requires: [R-VIEW-002, R-HIST-008, R-HIST-011]
design: [SCR-SHELL-06.S8, SCR-SHELL-06.I17, SCR-SHELL-06.S3, SCR-MODEL-02.I1, UC-MODEL-14]
hash: 6693addc6d28
pins: [specification@0.20.9]
---

C1: A-UI-1 MUST bring the area of interest of C2 and C3 into view, as C4 to C7 say, whenever steps become the chosen ones: by a click or the arrow keys in the history bar, by Roll back to here, by selecting their rows in the model tree, by dragging the rollback bar so that it stands just after a step, and by Roll to end.
C2: A-UI-1 MUST take as a step's area of interest, from the step's shapes as the view `step_shapes` gives them: for a sketch, the points of its curves in the model; for any other step, the points of the faces it changed on the bodies after it; and, where that gives no point (a step that is failed, not built or suppressed, a step that changed no face, a sketch without curves), the bounding box of the part's bodies as they are shown.
C3: A-UI-1 MUST take as the area of interest the union of the areas of C2 when several steps are chosen together, the bounding box of the part's bodies as shown for a part's row in the model tree, and that of the finished part's bodies after Roll to end.
C4: A-UI-1 MUST leave the camera where it is when the rectangle on the screen that holds the area of interest, as the camera sees it, has its centre within 15 % of the view's width and 15 % of its height of the view's centre and lies wholly inside the view less a margin of 7.5 % of the view's smaller side on every edge.
C5: A-UI-1 MUST otherwise move the camera so that the centre of that rectangle comes to the centre of the view within 2 px, keeping its azimuth, elevation and tilt within 0.01° and its projection.
C6: A-UI-1 MUST, when the rectangle after the move of C5 would not lie inside the view less the margin of C4, move the camera back until it does, with no more room than 2 px on its tightest side, and MUST never leave the camera closer to the area than it was (the camera's height after the move is at least that before it, within 0.1 %).
C7: A-REND-1 MUST make the move of C5 and C6 as one eased turn of at most 300 ms, as R-VIEW-002 C7 asks of a jump to a view, and at once, in the next picture, when the system asks for less motion.
C8: A-UI-1 MUST start the move no later than the first picture that shows the chosen step's shape, after the rebuild that a rollback starts, and take the area from that shape.
C9: A-UI-1 MUST stop the move where it is when the member moves the camera meanwhile, by a drag, a scroll, a key or a control of the view.
C10: A-UI-1 MUST leave the camera alone when a step is only hovered (R-HIST-012 C1), and when a click only changes the left side of the Split view (R-HIST-012 C7).
V1: A part of four steps is stepped through in the history bar and the model tree after the view was turned and zoomed; the camera is read after each move for the centre of the area on the screen, its direction, tilt, projection and height, the time the move took, and whether it moved at all.
