---
id: R-CAM-016
title: Operation names explain themselves
status: active
version: pending
rev: 1
page: REQ.CAM
slot: reqs
order: 16
source: [F-CAM-2.C4]
constrained_by: [A-UI-1]
design: [SCR-CAM-02.E1, UXR-CAM-002.C1, UXR-CAM-002.C2, UXR-CAM-002.V1]
requires: [R-CAM-009]
hash: 488b3aaec002
pins: [specification@0.21.4]
refs: [A-UI-1]
---

C1: A-UI-1 MUST hold one sentence of at most 90 characters for each of: Face, Pocket, Contour, Drill, Peck drill, Spot, Bore, Tap, Countersink, Engrave, V-carve, Relief rough, Relief finish, Pin holes, Isolation and Outline.
C2: A-UI-1 MUST show that sentence under the name in the operation panel and, on hover or keyboard focus, in the toolbar for every type that has a tool there.
C3: A-UI-1 MUST keep the sentences in the translatable strings.
C4: A-UI-1 MUST have one for every operation type.
V1: A member can read what Bore means without leaving the panel.
