---
id: A-SOLV-1
title: Sketch solver
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 6
level: component
realizes: [F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-4, F-SKT-5, F-SKT-6, F-SKT-7, F-SKT-8, F-ASM-4]
hash: 8da6cec743db
---

P1: provides: `solve(sketch, drag)` — new positions, or the reason there is no solution
P2: provides: degrees of freedom — the count, and each free direction with the geometry it moves
P3: provides: conflict report — the constraints that disagree, the redundant ones, and the fixes that would resolve it
P4: provides: valid constraints for a selection, and auto-constraint suggestions while drawing
P5: provides: rigid 2D placement — parts as bodies with constraints, and their free directions
K1: A solve of a sketch with 200 entities SHOULD finish in under 16 ms
K2: When no solution exists the solver MUST return the original positions unchanged
K3: The same sketch and drag MUST give the same result within 1e-6 mm
K4: PlaneGCS MUST be built as a separate shared library on the desktop, and its types MUST NOT leave this element
<!-- file: prose.md -->
Solves sketches: given lines, arcs and circles plus constraints and dimensions, it finds positions that satisfy all of them, and says what is still free. It wraps PlaneGCS, the solver from FreeCAD (SRC-15#p43, SRC-17#p3), and adds what HackCAD needs to explain itself: each remaining freedom as a direction, and each clash as the smallest useful set of rules that disagree.

The same solver places parts on boards and plates. There each part is a rigid body with two positions and an angle, and only the directions the solver reports as free may be moved by auto layout (SRC-15#p46).

The component is stateless: a sketch and a drag target go in, positions and a report come out. Property tests throw random drags at it and check that constraints still hold and that the count of freedoms is right (SRC-15#p58). The repeatability limit of 1e-6 mm is assumed. PlaneGCS is LGPL, so it is built as its own shared library. Its upstream source also uses Boost.Graph headers; that extra dependency is to be evaluated when the solver is first added.
