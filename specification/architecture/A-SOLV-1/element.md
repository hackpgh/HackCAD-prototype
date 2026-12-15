---
id: A-SOLV-1
title: Sketch solver
status: active
version: 0.8.0
rev: 1
page: ARCH.1
slot: elements
order: 6
level: component
realizes: [F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-4, F-SKT-5, F-SKT-6, F-SKT-7, F-SKT-8, F-ASM-4]
hash: c47ea691a3ce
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
