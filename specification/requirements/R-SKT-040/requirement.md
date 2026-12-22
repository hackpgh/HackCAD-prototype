---
id: R-SKT-040
title: "Add to this sketch, or show as reference: always asked"
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 40
source: [F-SKT-10.C3, F-SKT-10.AC3]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-038]
design: [SCR-SKETCH-06.E4, DLG-SKETCH-05, FL-SKETCH-03, UXR-SKETCH-003.C3]
hash: e35088de5039
pins: [specification@0.20.18]
---

C1: A-UI-1 MUST offer Add to this sketch and Show as reference on a selected card while a sketch is open.
C2: A-UI-1 MUST open a chooser with the same two choices when a card is dropped on the canvas of an open sketch, with neither preselected.
C3: A-UI-1 MUST preview the hovered choice in place: in the sketch's own line style for the first, and in violet dashes for the second.
C4: A-DOC-1 MUST change nothing until a choice is made, and nothing on Esc or a click elsewhere.
C5: A-DOC-1 MUST on Add to this sketch copy the source's geometry, constraints and dimensions into the open sketch as ordinary geometry, as one undo step.
C6: A-UI-1 MUST NOT offer the open sketch itself.
V1: Each route leads to the question, and the document is unchanged until it is answered.
