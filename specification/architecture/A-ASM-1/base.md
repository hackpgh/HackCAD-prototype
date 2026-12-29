---
id: A-ASM-1
title: Assembly and joint solver
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 15
level: component
realizes: [F-ASM-1, F-ASM-2, F-ASM-3, F-ASM-4, F-WOOD-8, F-SKT-11]
hash: de1f562ce55b
---

P1: provides: instances and sub-assemblies — insert, move, group, and edit the source part in place
P2: provides: `solve(assembly, joint values)` — a transform for every instance, its free movements, or the joints that disagree
P3: provides: joint suggestions from matching connectors
P4: provides: part positioning constraints with Placed, Partly placed and Free states
P5: provides: interference check — pairs that overlap, with the volume, and pairs closer than a given gap
P6: provides: exploded order and bill of materials grouped by process
U1: uses A-DOC-1 — assembly commands and the reference graph
U2: uses A-EVAL-1 — shapes of the parts
U3: uses A-KERN-1 — interference and distance
U4: uses A-SOLV-1 — flat placement of parts as rigid bodies
U5: uses A-LIB-1 — connectors and footprints of library parts
K1: An instance MUST NOT copy the geometry of its source
K2: Reference bodies MUST be left out of the bill of materials and exports
K3: A joint that cannot be satisfied MUST be reported, and every instance MUST keep its last valid place
K4: An assembly of 500 instances MUST stay interactive: solving one dragged joint SHOULD take under 16 ms
<!-- file: prose.md -->
Puts parts together. An instance is only a reference to a part, library item, board or sub-assembly, plus a transform, so a 500-part assembly stays light (SRC-15#p45). Joints (fastened, revolute, slider, cylindrical, planar, ball) are solved by a small rigid-body solver that finds where every instance sits and how it can still move.

Flat placement, such as a button that must line up with a case opening, is a different problem and goes to the sketch solver with each part as a rigid body (SRC-15#p46). The result of either is a transform and a state in plain words: Placed, Partly placed or Free.

The component also answers questions about the whole: what overlaps, what order it explodes in, and what to buy, print and cut, grouped by fabrication process. The 16 ms target for a dragged joint is assumed from the sketch budget; the sources ask only that 500 parts stay interactive (SRC-15#p21).
