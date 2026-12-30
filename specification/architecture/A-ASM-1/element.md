---
id: A-ASM-1
title: Assembly and joint solver
status: active
version: pending
rev: 3
page: ARCH.1
slot: elements
order: 15
level: component
realizes: [F-ASM-1, F-ASM-2, F-ASM-3, F-ASM-4, F-WOOD-8, F-SKT-11]
hash: ece90231f05a
refs: [A-DOC-1, A-EVAL-1, A-KERN-1, A-LIB-1, A-SOLV-1]
---

P1: provides: instances and sub-assemblies — insert, move, group, and edit the source part in place
P2: provides: `solver::solve(problem)`, `pull` and `drive` — a transform for every instance and the values of every joint, or a set of joints that disagree; `ways` gives the free movements of every instance
P3: provides: joint suggestions from the connectors of a library part, and fixed joints for parts that touch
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
