---
id: R-SKT-047
title: A selected sketch is drawn in place in the 3D view
status: active
version: 0.18.0
rev: 8
page: REQ.SKT
slot: reqs
order: 47
source: [F-SKT-1.C7, F-SKT-1.AC7, F-SKT-1.AC10, SRC-38, SRC-40]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-005, R-SKT-006, R-VIEW-003]
design: [SCR-MODEL-01.E7, SCR-MODEL-01.S5, SCR-MODEL-01.I4, SCR-MODEL-01.I5]
hash: 5deac4cbe396
refs: [A-REND-1, A-UI-1, R-VIEW-003]
pins: [specification@0.21.1]
---

C1: A-UI-1 MUST select a sketch outside sketch mode on a click on its row in the model tree or on its card in the Sketches tab, add a sketch to the selection on Shift+click, or take it out again, in either list, and keep it in the one selection of the document, marked in both lists.
C2: A-REND-1 MUST draw each selected sketch, while no sketch is open, with its plane as a rectangle along the sketch's own axes, in the plane colour filled at 12 % opacity with a 1 px border, reaching beyond the sketch's shapes by 15 % of their larger side on every side, or the size of the origin planes about its origin for a sketch with no shapes; as many sketches as the view's 24 layers leave room for, at most two (11 layers each).
C3: A-REND-1 MUST draw the curves of a selected sketch 2 px wide in the accent colour, and its closed regions filled in the accent colour at 15 % opacity.
C4: A-REND-1 MUST draw at the origin of a selected sketch a red arrow along its X axis, a green arrow along its Y axis and a blue arrow along its normal, each 40 px long on screen, the blue one on the side to which a positive extrude distance goes.
C5: A-REND-1 MUST draw dashed, at 50 % opacity, the parts of the rectangle, curves and arrows of C2 to C4 that a body hides.
C6: A-UI-1 MUST label the rectangle, centred under its corner nearest the bottom of the view (above it where there is no room), with the sketch's name and what it lies on, the face named in the core's words, such as "Sketch 2 · on Side 1 of Extrude 1", "Sketch 2 · on Top face of Extrude 1" or "Sketch 1 · on Front plane", drawn over everything in the view, the planes and bodies included, so that its whole text can be read from every side.
C7: A-UI-1 MUST NOT move the camera when a sketch is selected.
C8: A-UI-1 MUST keep a selected sketch selected and drawn in place on a click, plain or with Shift, where no part of a body is under the pointer (on empty space or on the drawing of C10), and on a box drag (Shift + drag, R-VIEW-003.C6) that encloses or crosses no part of a body, wherever the box lies, and stop drawing it only when it leaves the selection: on Esc, on another selection, on Shift+click on its drawing or in the lists, or when it is opened.
C9: A-REND-1 MUST draw a sketch that has lost its face where it last lay, and label it with its name and "· lost its face".
C10: A-REND-1 MUST find under the pointer the drawing of a selected sketch: its curves within 6 px, its filled regions and its label anywhere, and its plane rectangle only where no face of a body, and no edge or vertex of a body within 6 px, is under the pointer; a body face that hides them, as in C5, is found first.
C11: A-UI-1 MUST, on a click on the drawing of C10, select that sketch alone and keep it drawn in place, take it out of the selection on Shift+click, and open it on a double-click.
C12: A-UI-1 MUST draw the curves of a sketch whose drawing (C10) is under the pointer 3 px wide in the hover colour, within 50 ms of the pointer stopping.
C13: A-UI-1 MUST, when a sketch is left by Finish sketch, Esc or a switch to another workspace, select that sketch alone, a new one as well as one opened again, so that it is marked in the model tree and the Sketches tab and drawn in place; listing the sketches again MUST NOT change the selection.
V1: A sketch on the side face of a box is selected from the model tree and from the Sketches tab; the drawn rectangle, curves, arrows and label are read from the view, the camera is compared before and after, and the normal arrow is compared with the direction of an extrude of the sketch; clicks on its curves, region, label and bare plane keep it selected, a click on empty space keeps it selected, and Esc or a click on the box replaces it.
