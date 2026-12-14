---
id: R-SKT-008
title: Draw lines, arcs, circles and rectangles
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 8
source: [F-SKT-2.C1, F-SKT-2.C3, F-SKT-2.C5, F-SKT-2.AC1]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-001]
design: [SCR-SKETCH-01.E1, SCR-SKETCH-01.E4, SCR-SKETCH-01.I3, SCR-SKETCH-01.I4, SCR-SKETCH-01.I7]
hash: 76358db2472f
pins: [specification@0.5.0]
---

C1: A-UI-1 MUST draw a chain of lines from successive clicks, joined by coincident constraints, and end it on a double-click or Esc.
C2: A-UI-1 MUST draw an arc tangent to the line when the member drags from a line's end point with the Line tool.
C3: A-UI-1 MUST draw an arc from three points, or from a centre, a start and an end.
C4: A-UI-1 MUST draw a circle from its centre and a point on it.
C5: A-UI-1 MUST draw a rectangle from two corners, or from its centre and a corner while Ctrl is held or the centred option is on.
C6: A-DOC-1 MUST create a rectangle as four joined lines, two horizontal and two vertical, with the centre held by a symmetric constraint when it was drawn from the centre.
C7: A-UI-1 MUST show the sizes of the shape being drawn as editable values, where a typed value replaces the mouse's and Tab moves to the next.
C8: A-DOC-1 MUST keep each typed size as a driving dimension, and no dimension for a size set by the mouse.
C9: A-DOC-1 MUST NOT create a shape of zero length, width or radius.
C10: A-DOC-1 MUST let any entity be switched to and from construction, and leave construction entities out of regions.
C11: A-DOC-1 MUST record each finished shape as one undo step.
V1: Scripted clicks and typed values give entities with the exact coordinates and constraints expected.
