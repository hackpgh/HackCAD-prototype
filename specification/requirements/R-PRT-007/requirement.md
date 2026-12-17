---
id: R-PRT-007
title: Support check
status: active
version: 0.2.0
rev: 0
page: REQ.PRT
slot: reqs
order: 7
source: [F-PRT-3.C3, F-PRT-3.AC1, F-PRT-3.AC2]
constrained_by: [A-PRT-1, A-REND-1, A-UI-1]
design: [SCR-PRINT-01.S3, SCR-PRINT-01.A1]
requires: [R-PRT-001]
hash: ed0fac5bbb7a
pins: [specification@0.10.15]
---

C1: A-PRT-1 MUST mark as overhang every downward-facing surface whose angle from vertical is more than 45.5°, except surfaces within 0.05 mm of the bed.
C2: A-PRT-1 MUST join touching overhang surfaces into areas, ignore areas below 1 mm², and return the number of areas and their total size projected on the bed.
C3: A-REND-1 MUST draw overhang areas in red with hatching while the check is shown.
C4: A-UI-1 MUST report "Supports: none needed" or "Supports needed: n areas".
C5: A-UI-1 MUST suggest tree supports when an overhang area lies above another surface of the same body rather than above the bed.
C6: A-PRT-1 MUST use the angle of the printer profile when it has one, and 45° otherwise.
V1: Surfaces at 44°, 45° and 46° fall on the right side of the limit, and faces on the bed are never marked.
