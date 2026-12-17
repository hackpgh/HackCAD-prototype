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
pins: [specification@0.10.28]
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
