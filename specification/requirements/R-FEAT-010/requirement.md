---
id: R-FEAT-010
title: Fillet edges in groups
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 10
requires: [R-HIST-005, R-FEAT-009]
source: [F-FEAT-3.AC1, F-FEAT-3.AC2, F-FEAT-3.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, A-NAME-1, A-UI-1, A-PRM-1, M-FEAT-1, A-DOC-1]
design: [SCR-MODEL-06.E1, SCR-MODEL-06.E2, SCR-MODEL-06.E3, SCR-MODEL-06.E4, SCR-MODEL-06.E5, SCR-MODEL-06.E9, SCR-MODEL-06.S1, SCR-MODEL-06.S4, SCR-MODEL-06.I1, SCR-MODEL-06.I2]
hash: 683155a59a42
pins: [specification@0.10.15]
---

C1: A-DOC-1 MUST store in one fillet step any number of groups, each with a letter, a set of edges and one radius.
C2: A-EVAL-1 MUST round all groups of a step together, so that the result does not depend on the order of the groups.
C3: A-DOC-1 MUST let a group take its radius from another group of the step or from a parameter, and refuse a chain of groups that leads back to itself.
C4: A-KERN-1 MUST return the chain of edges that continue a picked edge smoothly (within 0.1°); with Tangent chain on, the step MUST follow that chain after every rebuild.
C5: A-KERN-1 MUST return all inside edges of a body, those whose faces meet at more than 180° measured through the material.
C6: A-DOC-1 MUST keep an edge in one group at most, and the letters of the other groups when a group is removed.
C7: A-UI-1 MUST show the group letter on each picked edge and move an edge to another group when its badge is dragged there.
V1: The case and the ribbed plate of the tutorials are rounded, changed and measured.
