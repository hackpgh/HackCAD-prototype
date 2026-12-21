---
id: R-FEAT-011
title: Chamfer by distance, two distances or angle
status: active
version: 0.14.4
rev: 1
page: REQ.FEAT
slot: reqs
order: 11
requires: [R-FEAT-010]
source: [F-FEAT-3.AC4]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1]
design: [SCR-MODEL-06.E7, SCR-MODEL-06.E8, SCR-MODEL-06.I3]
hash: 32e05c356bdc
pins: [specification@0.19.16]
refs: [A-EVAL-1, A-UI-1, R-FEAT-010]
---

C1: A-EVAL-1 MUST bevel the edges of each group by Equal distance, Two distances, or Distance + angle, with groups, chains and references as in R-FEAT-010.
C2: A-EVAL-1 MUST measure a distance along the face from the edge, and the angle from the face that carries the distance, from more than 0° to less than 90°.
C3: A-EVAL-1 MUST exchange the two faces of a group's edges with Flip side, which each group has on its own, and keep the same face first along a whole chain.
C4: A-UI-1 MUST keep edges, groups and first values when the member switches between Fillet and Chamfer.
V1: The label tab of the bin is bevelled and its slope measured.
