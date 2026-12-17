---
id: R-ASM-011
title: Positioning constraints for parts
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 11
source: [F-ASM-4.AC1, F-ASM-4.AC2, F-ASM-4.AC5, F-ASM-4.C1, F-ASM-4.C3]
constrained_by: [A-ASM-1, A-SOLV-1]
design: [SCR-ASM-04.E1, SCR-ASM-04.E2, SCR-ASM-04.E3, SCR-ASM-04.E5, SCR-ASM-04.S1, SCR-ASM-04.S2]
requires: [R-ASM-001]
hash: affeb4a4b341
pins: [specification@0.10.15]
---

C1: A-ASM-1 MUST offer centre on, concentric, distance, align (horizontal or vertical), equal spacing, symmetric, angle and lock position, between parts, or between a part and a face, edge or opening.
C2: A-SOLV-1 MUST solve them with each part as a rigid body with two shifts and one turn on the chosen plane, within 0.001 mm and 0.001 degrees.
C3: A-ASM-1 MUST keep constraints when their target moves or changes size.
C4: A-ASM-1 MUST move the part with it.
C5: A-ASM-1 MUST refuse a constraint that contradicts others.
C6: A-ASM-1 MUST leave all parts in place when it refuses one.
C7: A-ASM-1 MUST show the sketches' conflict card with the constraints in words.
C8: A-ASM-1 MUST mark a constraint whose target no longer exists, keep the part where it is, and offer to pick again.
C9: A-ASM-1 MUST accept values, units and parameters for distance, equal spacing and angle.
C10: A-ASM-1 MUST solve 50 parts with 100 constraints within 16 ms on the minimum hardware.
V1: A display centred on its opening follows the opening.
