---
id: R-ELEC-025
title: Reference board typed from measurements
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 25
source: [F-ELEC-9.C4, F-ELEC-9.AC4, F-ELEC-9.AC5, SRC-23#p13]
requires: [R-ELEC-011]
constrained_by: [A-ELEC-1, A-PRM-1, A-UI-1]
design: [DLG-ELEC-01.E6, DLG-ELEC-01.I4, DLG-ELEC-07.E1, DLG-ELEC-07.E2, DLG-ELEC-07.E3, DLG-ELEC-07.E4, DLG-ELEC-07.S1, DLG-ELEC-07.I1, DLG-ELEC-07.I2, DLG-ELEC-07.A1]
hash: d3d19eec5eb8
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-PRM-1]
---

C1: A-ELEC-1 MUST create a reference board from length, width, thickness (1.6 mm to start), mounting holes, ports, and the tallest part above and below.
C2: A-ELEC-1 MUST place four holes given by their spacing in both directions centred on the board, and let each be moved afterwards.
C3: A-ELEC-1 MUST place a port by its edge, the distance along that edge, its width, its height and its height above the board.
C4: A-ELEC-1 MUST refuse a hole that is not completely inside the outline, naming it.
C5: A-PRM-1 MUST accept sizes in any unit and keep the text that was typed, whatever the project's unit; the rows of holes and ports are kept as lengths and shown in the project's unit.
C6: A-ELEC-1 MUST give the reference board the mode Reference, so that it is left out of exports and the BOM, and describe it in the common form of a board, so that enclosures can use it like any other board (#122 builds Enclosure).
V1: 100 × 70 mm with holes 92 × 62 mm apart puts the holes 4 mm from each edge, also in an inch project.
