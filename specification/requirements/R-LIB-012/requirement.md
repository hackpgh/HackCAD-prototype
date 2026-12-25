---
id: R-LIB-012
title: Insert the space's machines with their travel
status: active
version: pending
rev: 1
page: REQ.LIB
slot: reqs
order: 12
requires: [R-LIB-004]
source: [F-LIB-2.AC6, F-LIB-2.C5]
constrained_by: [A-LIB-1, A-PROF-1, A-REND-1, M-LIB-1]
design: [SCR-LIB-02.E9, SCR-LIB-02.S4]
hash: 29385ff48c78
pins: [specification@0.20.18]
refs: [A-LIB-1, A-REND-1]
---

C1: A-LIB-1 MUST offer each machine of the space's profile that has a body, and insert it as a Reference only.
C2: A-LIB-1 MUST supply, with each machine, the box its moving parts reach, per axis from the smallest to the largest position, and the footprint of its feet.
C3: A-REND-1 MUST draw the travel box see-through with dashed edges when Travel envelope is on, which is the default for machines.
C4: A-LIB-1 MUST report which bodies of the project reach into the travel box.
C5: A-LIB-1 MUST ship the Shapeoko 3 XL as a machine body with its outside size, feet and travel, with its source stated.
V1: A stand with one post that is too high is checked against the machine.
