---
id: R-LIB-018
title: The shape of a library part, seen from a side
status: active
version: 0.21.0
rev: 0
page: REQ.LIB
slot: reqs
order: 18
hash: f383fbf74278
source: [F-SKT-13.C1, F-SKT-13.C2, F-SKT-13.C4, F-SKT-13.C6, F-SKT-13.AC1, F-SKT-13.AC2, F-SKT-13.AC4, SRC-44]
constrained_by: [A-KERN-1, A-LIB-1, A-SOLV-1, M-LIB-1, M-SKT-1]
requires: [R-LIB-001, R-SKT-026, R-SKT-052]
design: [SCR-LIB-01.E9, SCR-LIB-01.S6]
refs: [A-KERN-1, A-LIB-1, A-SOLV-1, R-SKT-026, R-SKT-052]
pins: [specification@0.21.4]
---

C1: A-KERN-1 MUST give the shape of a library part, built at a chosen size and with chosen settings, as seen square from the top, the front and the side of the part's own frame (against its z axis, along its y axis and against its x axis); a part whose file says that its top is below MUST be seen for its top along its z axis.
C2: A-KERN-1 MUST give as the shape the outer outline of the part, and on request also the edges inside it that are seen from that side, without the hidden ones, without those between faces that join smoothly, and without any line twice.
C3: A-KERN-1 MUST keep the kind of curve as R-SKT-026.C2 says, and join pieces that lie on one line or one circle into one.
C4: A-LIB-1 MUST bring a closed chain of a sketch of the part that gives the outline, or a part of it, in with the entities, the rules and the sizes it has there, a polygon as a polygon of R-SKT-052, with the sizes as numbers at the chosen size and without the rules that hold the sketch to its axes, to its origin or in place.
C5: A-SOLV-1 MUST give the lines, arcs and circles that C4 does not cover rules and sizes of their own: ends that meet, tangents, on one line, parallel, square to each other, equal and concentric where they hold, and sizes and angles for the rest; no rule MUST hold a line to the axes, as the shape can be turned.
C6: A-SOLV-1 MUST leave a shape with exactly three free motions, its place in two directions and its angle, and no rule that repeats another, whichever of C4 and C5 made it; circles about one centre alone have only the two of place, as turning them changes nothing.
C7: A-LIB-1 MUST hold a shape with splines or ellipses together as one, so that C6 holds for it too, and say that it did.
C8: A-LIB-1 MUST place the shape with the axis of the part, seen from the top, or the middle of its extent, seen from the front or the side, at 0,0, as a point of the shape that rules can use.
C9: A-LIB-1 MUST give a reason in place of a shape for a side from which the part has no closed outline, or only one narrower or lower than 0.01 mm, and for an outline that no rules hold.
V1: The shape of every built-in part is made from the three sides at its smallest and largest size, and its extent is compared with that of the body.
<!-- file: TC-1.md -->
---
id: TC-1
title: A hex nut from the top and the side
verifies: [C1, C3, C4, C5, C6, C8]
---

Framework: GoogleTest.

**Given** the built-in metric hex nut at M3 (5.5 mm across the flats, 2.4 mm high).

**When** its shape is made from the top, the front and the side, without inner edges.

**Then** from the top it is one polygon of 6 sides, 5.5 mm across its flats and 6.351 mm across its corners within 0.001 mm, with its centre at 0,0; from the front and the side it is a rectangle 2.4 mm high, one of them as wide as the corners and the other as wide as the flats; each has exactly three degrees of freedom and no redundant rule.
<!-- file: TC-2.md -->
---
id: TC-2
title: A motor with its inner edges
verifies: [C2, C3, C5, C6, C9]
---

Framework: GoogleTest.

**Given** the built-in NEMA 17 motor.

**When** its shape is made from the side its shaft is on, first without and then with inner edges; a part made for the test with no closed outline from one side is asked for that side.

**Then** without inner edges it has the outer outline only; with them also the Ø22 mm boss, the Ø5 mm shaft and four holes on a 31 mm square, each once and no hidden edge; both have three degrees of freedom; the part without an outline gives a reason.
<!-- file: TC-3.md -->
---
id: TC-3
title: Every built-in part from three sides
verifies: [C1, C6, C7]
---

Framework: GoogleTest.

**Given** every part of the built-in library at its smallest and its largest size.

**When** its shape is made from the three sides.

**Then** each side gives a shape whose extent equals that of the body from there within 0.01 mm and which has three degrees of freedom, or two when it is only circles about one centre, or a reason; a shape held together as one says so.
<!-- file: prose.md -->
**Requirement.** For any library part, at any of its sizes, the core gives the outline seen from the top, the front or the side, on request with the edges seen inside it. It comes with rules and sizes, so that it can be moved and turned but not pulled out of shape. Where a sketch of the part itself has the outline, its own rules are used, so a nut gives a real polygon.

**Rationale.** The library already holds the dimensions a maker needs for a pocket or an opening (SRC-44). A bare set of lines would fall apart at the first drag; with its rules in place, the member only says where it goes. Seen from the side, the same part gives the opening for one that stands on edge.

**Verification.** Shapes are compared with the published sizes and with the bodies.

- TC-1 (GoogleTest): A hex nut from the top and the side.
- TC-2 (GoogleTest): A motor with its inner edges.
- TC-3 (GoogleTest): Every built-in part from three sides.
