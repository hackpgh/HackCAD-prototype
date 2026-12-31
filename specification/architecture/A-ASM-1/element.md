---
id: A-ASM-1
title: Assembly and joint solver
status: active
version: pending
rev: 4
page: ARCH.1
slot: elements
order: 15
level: component
realizes: [F-ASM-1, F-ASM-2, F-ASM-3, F-ASM-4, F-WOOD-8, F-SKT-11]
hash: d8a2bb29f18d
refs: [A-DOC-1, A-EVAL-1, A-KERN-1, A-LIB-1, A-SOLV-1]
---

P1: provides: instances and sub-assemblies — insert, move, group, and edit the source part in place
P2: provides: `solver::solve(problem)`, `pull` and `drive` — a transform for every instance and the values of every joint, or a set of joints that disagree; `free_movements` counts the free movements of every instance, and `free_ways` finds their directions
P3: provides: joint suggestions from the connectors of a library part, and fixed joints for parts that touch
P4: provides: part positioning constraints between parts and to a face, edge or opening, solved together with the joints, and the state of each part — Placed, Partly placed with its free directions, or Free — in the view `placements`
P5: provides: interference check — pairs that overlap, with the volume, and pairs closer than a given gap
P6: provides: exploded order and bill of materials grouped by process
U1: uses A-DOC-1 — assembly commands and the reference graph
U2: uses A-EVAL-1 — shapes of the parts
U3: uses A-KERN-1 — interference and distance
U4: uses A-SOLV-1 — only the look and the words of the conflict card; it solves nothing for the assembly
U5: uses A-LIB-1 — connectors and footprints of library parts
K1: An instance MUST NOT copy the geometry of its source
K2: Reference bodies MUST be left out of the bill of materials and exports
K3: A joint that cannot be satisfied MUST be reported, and every instance MUST keep its last valid place
K4: An assembly of 500 instances MUST stay interactive: solving one dragged joint SHOULD take under 16 ms
