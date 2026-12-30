---
id: R-ASM-002
title: Sub-assemblies
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 2
source: [F-ASM-1.AC2, F-ASM-1.AC4, F-ASM-1.C2]
constrained_by: [A-ASM-1]
design: [SCR-ASM-01.E2, SCR-ASM-01.I4]
requires: [R-ASM-001]
hash: 0deb55a80f64
pins: [specification@0.21.4]
---

C1: A-ASM-1 MUST create a sub-assembly from selected instances, or an empty one by name, keeping every part where it is in space.
C2: A-ASM-1 MUST keep joints between the members inside the sub-assembly.
C3: A-ASM-1 MUST move a sub-assembly as one body in the assembly that holds it unless one of its own joints is marked as movable from outside.
C4: A-ASM-1 MUST allow sub-assemblies inside sub-assemblies, to a depth of at least 8.
C5: A-ASM-1 MUST refuse to place an assembly inside itself, directly or through others, naming the chain.
C6: A-ASM-1 MUST be able to dissolve a sub-assembly, keeping all parts in place and joining them as they were.
C7: A-UI-1 MUST let a sub-assembly be opened in place with the rest dimmed, and folded in the tree.
V1: The gantry moves along the rails with one slider joint.
