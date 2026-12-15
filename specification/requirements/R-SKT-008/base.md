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
<!-- file: TC-1.md -->
---
id: TC-1
title: A centred 42 × 42 rectangle
verifies: [C5, C6, C7, C8]
---

Framework: Qt Test.

**Given** an empty sketch on the Top plane with the Rectangle tool active.

**When** Ctrl is held, the origin is clicked, the mouse is moved, and 42, Tab, 42, Enter are typed.

**Then** the corners are (±21, ±21) within 1e-6 mm, the two sizes are driving dimensions, and the state is `defined`.
<!-- file: TC-2.md -->
---
id: TC-2
title: A chain of lines with a tangent arc
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** the Line tool.

**When** (0,0) and (40,0) are clicked, the mouse drags from (40,0) to (50,10), and (50,40) is double-clicked.

**Then** there are two lines and an arc, joined at (40,0) and (50,10), with a tangent rule at (40,0), and the tool is ready to start a new chain.
<!-- file: TC-3.md -->
---
id: TC-3
title: Arc and circle
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** the points (0,0), (10,10), (20,0).

**When** an arc is made through the three points; a circle is made with its centre at (5,5) through (5,16).

**Then** the arc's centre is (10,0) and its radius 10; the circle's radius is 11.
<!-- file: TC-4.md -->
---
id: TC-4
title: No size, no shape
verifies: [C9]
---

Framework: GoogleTest.

**Given** an empty sketch.

**When** a rectangle is requested with both corners at (5,5), and a circle with radius 0.

**Then** both are refused, and the sketch is empty.
<!-- file: TC-5.md -->
---
id: TC-5
title: Construction
verifies: [C10]
---

Framework: GoogleTest.

**Given** a rectangle with a vertical line drawn from its bottom edge to its top edge.

**When** the vertical line is switched to construction, and then back.

**Then** there is one region while it is construction and there are two after it is switched back.
<!-- file: TC-6.md -->
---
id: TC-6
title: Undo takes back a whole shape
verifies: [C11]
---

Framework: GoogleTest.

**Given** a sketch in which a rectangle was just drawn with a typed width.

**When** undo runs once.

**Then** the sketch is empty.
<!-- file: prose.md -->
**Requirement.** Lines are drawn from click to click and joined at their ends; a double-click or Esc stops. Dragging from the end of a line gives an arc that continues it smoothly. An arc can be drawn from three points or from centre, start and end; a circle from its centre and a point on it. A rectangle is drawn from two corners, or from the centre while Ctrl is held. It is four joined lines that stay level and upright, and a centred one stays centred.

While a shape is drawn, its sizes appear as fields. Typing replaces the mouse's value, and Tab moves to the next. A typed size becomes a dimension; a size set by the mouse stays free. A click that would give a shape of zero size makes nothing.

Any item can be turned into a dashed construction helper, which guides other geometry but makes no region. Each finished shape is one undo step.

**Rationale.** Typed sizes become dimensions because the member has said what the size must be. Sizes set by the mouse stay free, and are shown as free, so that the member decides which ones matter.

**Verification.** Scripted clicks and typed values give entities with the exact coordinates and constraints expected.

- TC-1 (Qt Test): A centred 42 × 42 rectangle.
- TC-2 (Qt Test): A chain of lines with a tangent arc.
- TC-3 (GoogleTest): Arc and circle.
- TC-4 (GoogleTest): No size, no shape.
- TC-5 (GoogleTest): Construction.
- TC-6 (GoogleTest): Undo takes back a whole shape.
