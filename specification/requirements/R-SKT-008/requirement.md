---
id: R-SKT-008
title: Draw lines, arcs, circles and rectangles
status: active
version: 0.8.12
rev: 1
page: REQ.SKT
slot: reqs
order: 8
source: [F-SKT-2.C1, F-SKT-2.C3, F-SKT-2.C5, F-SKT-2.AC1]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-001]
design: [SCR-SKETCH-01.E1, SCR-SKETCH-01.E4, SCR-SKETCH-01.E12, SCR-SKETCH-01.I3, SCR-SKETCH-01.I4, SCR-SKETCH-01.I7, SCR-SKETCH-01.I10, SCR-SKETCH-01.I11, SCR-SKETCH-01.I12]
hash: 83a34bfb705e
pins: [specification@0.10.15]
refs: [A-DOC-1, A-UI-1]
---

C1: A-UI-1 MUST draw a chain of lines from successive clicks, joined by coincident constraints, and end it on a double-click or Esc.
C2: A-UI-1 MUST draw an arc tangent to the line when the member drags from the end point of a line or arc with the Line tool.
C3: A-UI-1 MUST draw an arc from three points, or from a centre, a start and an end.
C4: A-UI-1 MUST draw a circle from its centre and a point on it.
C5: A-UI-1 MUST draw a rectangle from two corners, or from its centre and a corner while Ctrl is held or the centred option is on.
C6: A-DOC-1 MUST create a rectangle as four joined lines, two horizontal and two vertical, with the centre held by a symmetric constraint when it was drawn from the centre.
C7: A-UI-1 MUST show the sizes of the shape being drawn as editable values, where a typed value replaces the mouse's and Tab moves to the next.
C8: A-DOC-1 MUST keep each typed size as a driving dimension, and no dimension for a size set by the mouse.
C9: A-DOC-1 MUST NOT create a shape of zero length, width or radius.
C10: A-DOC-1 MUST let any entity be switched to and from construction, and leave construction entities out of regions.
C11: A-DOC-1 MUST record each finished shape as one undo step, and each line of a chain as one.
C12: A-UI-1 MUST end a chain of lines also on Enter and when it comes back to its first point.
C13: A-UI-1 MUST keep an unfinished shape while the view is panned, orbited, zoomed or scrolled, and place its points where the pointer is on the sketch's plane.
C14: A-UI-1 MUST drop only the unfinished shape when another tool is chosen, and keep everything that is finished.
C15: A-UI-1 MUST continue a chain from the last line that is left when lines of it are undone while it is drawn.
C16: A-UI-1 MUST place the next point of a shape also where a drag from the one before ends.
C17: A-UI-1 MUST refuse to place a point while the sketch is seen from its side, and say so in the hint bar.
V1: Scripted clicks and typed values give entities with the exact coordinates and constraints expected.
