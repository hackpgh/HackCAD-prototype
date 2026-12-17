---
id: R-ASM-003
title: Large assemblies stay quick
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 3
source: [F-ASM-1.AC3, F-ASM-1.C3, F-ASM-1.C4]
constrained_by: [A-REND-1, A-ASM-1]
design: [SCR-ASM-01.E4, SCR-ASM-01.S2]
requires: [R-ASM-002]
hash: a7678419d8bd
pins: [specification@0.10.15]
---

C1: A-REND-1 MUST draw all instances of the same source and size from one mesh in memory.
C2: A-REND-1 MUST keep at least 30 frames a second on the minimum hardware while a 500-part assembly with 2 million triangles is turned, and 60 at 500,000 triangles.
C3: A-ASM-1 MUST respond to dragging one jointed part in that assembly within 33 ms a step.
C4: A-REND-1 MUST draw folded sub-assemblies that are not being edited in simplified form, with their outer size kept within 1%.
C5: A-REND-1 MUST return to full detail when they are opened or selected.
C6: A-REND-1 MUST use full detail for interference checks, exports and drawings, whatever is on the screen.
C7: A-UI-1 MUST say in the status block which groups are simplified.
V1: A 500-part assembly can be turned, selected and dragged without noticeable delay.
