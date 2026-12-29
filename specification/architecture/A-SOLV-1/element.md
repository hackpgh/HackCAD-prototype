---
id: A-SOLV-1
title: Sketch solver
status: active
version: pending
rev: 7
page: ARCH.1
slot: elements
order: 6
level: component
realizes: [F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-4, F-SKT-5, F-SKT-6, F-SKT-7, F-SKT-8, F-ASM-4]
hash: 2336ac986dd1
---

P1: provides: `solve(sketch)` and a `Drag` that is stepped to the pointer — new positions, or the reason there is no solution
P2: provides: degrees of freedom — the count, each free direction with the geometry it moves, how each shape can move as a whole, and the sizes and places that are still missing
P3: provides: conflict report — the constraints that disagree, the redundant ones, and for a new or changed constraint the fixes that would resolve it, each with the geometry it leads to
P4: provides: refusal of a constraint that does not fit its entities, and auto-constraint suggestions while drawing
P5: provides: rigid 2D placement — parts as bodies with constraints, and their free directions (not built yet)
P6: provides: the sketch editing that needs the solver — fillet, offset, trim and extend, mirror, patterns and splines
P7: provides: lock position — the rules that hold the shapes of a selection where they are, adding only what is missing, and the dimension that a pick gives, with the size that a reference dimension measures
K1: A drag step of a sketch with 200 entities SHOULD finish in under 16 ms at the 95th percentile
K2: When no solution exists the solver MUST return the original positions unchanged
K3: The same sketch and drag MUST give the same result within 1e-6 mm
K4: PlaneGCS MUST be built as a separate shared library on the desktop, and its types MUST NOT leave this element
K5: The conflict report of a new rule SHOULD be complete within 3 s, and within 0.2 s on average, for the sketches of 200 shapes of the test corpus; it MUST name the same rules and the same ways whatever was asked before
