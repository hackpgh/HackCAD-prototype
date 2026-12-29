---
id: R-ASM-004
title: Joint types and solving
status: active
version: pending
rev: 1
page: REQ.ASM
slot: reqs
order: 4
source: [F-ASM-2.C1, F-ASM-2.AC1, F-ASM-2.AC4]
constrained_by: [A-ASM-1]
design: [DLG-ASM-01.E1, DLG-ASM-01.E2, DLG-ASM-01.E3, DLG-ASM-01.E6, DLG-ASM-01.S1, DLG-ASM-01.S2, DLG-ASM-01.S3, DLG-ASM-01.I2, SCR-ASM-01.E3]
requires: [R-ASM-001]
hash: 23eec3a055ad
refs: [A-ASM-1]
---

C1: A-ASM-1 MUST offer these joints with these free movements: fixed, none; slider, along one line; revolute, around one axis; cylindrical, along and around one axis; planar, two directions in a plane and a turn in it; ball, all turns about a point.
C2: A-ASM-1 MUST satisfy every joint within 0.001 mm and 0.001 degrees.
C3: A-ASM-1 MUST find, for chains and closed loops, the solution nearest to the current position.
C4: A-ASM-1 MUST NOT jump to a mirrored solution.
C5: A-ASM-1 MUST, when no solution exists, leave all parts where they are and name a set of joints that contradict each other of which none can be left out.
C6: A-ASM-1 MUST report joints that repeat what others already fix as "not needed".
C7: A-ASM-1 MUST NOT treat them as an error when they agree.
C8: A-ASM-1 MUST refuse picks that cannot form the joint: at least one of the two has to be a line, a flat face or a point that suits the type, and only a fixed joint takes two whole parts.
C9: A-ASM-1 MUST say which geometry it needs.
C10: A-ASM-1 MUST keep one part of the assembly, and one of every sub-assembly, still: the first one inserted, unless the member chooses another.
V1: Each joint allows exactly its own movements and no others.
