---
id: R-VIEW-006
title: Section view in the viewport
status: active
version: 0.21.1
rev: 2
page: REQ.VIEW
slot: reqs
order: 6
source: [F-VIEW-3.AC1, F-VIEW-3.AC2, F-VIEW-3.AC3, F-VIEW-3.C1, F-VIEW-3.C2, F-VIEW-3.C3, SRC-15#p18, SRC-18#p28, F-VIEW-3.AC4]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-07, UC-SHELL-04]
requires: [R-VIEW-002]
hash: 93d8ea1cb288
pins: [specification@0.20.9]
refs: [A-REND-1, A-UI-1]
---

C1: A-UI-1 MUST offer the planes front, top, right and any picked flat face, with the plane moved by its arrow or a typed offset, and "Flip" to show the other half.
C2: A-REND-1 MUST hide everything on one side of the plane and fill the cut faces with the body's colour and diagonal hatching.
C3: A-REND-1 MUST update the slice while the plane is dragged, at 30 frames per second or more for 500,000 triangles on the hardware floor.
C4: A-REND-1 MUST draw cut faces true to the geometry within 0.1 mm for bodies up to 500 mm.
C5: A-UI-1 MUST NOT add a feature, change the document or change any export or project picture because of a section.
C6: A-UI-1 MUST let selection and highlighting work on what is still visible, and ignore what is hidden.
C7: A-UI-1 MUST show that a section is on after its panel is closed, and end it with "Close section" in the panel, which the chip opens again.
V1: A 2 mm wall shows as a filled band 2 mm wide.
