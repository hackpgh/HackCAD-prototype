---
id: A-PRT-1
title: Print preparation
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 13
level: component
realizes: [F-PRT-1, F-PRT-2, F-PRT-3, F-XCH-2]
hash: 63ea82adcfe7
---

P1: provides: bed check — which bodies do not fit, in which direction and by how much
P2: provides: orientation candidates — each with support area, height and a finish rating
P3: provides: support check — faces steeper than the printer's overhang limit
P4: provides: plate packing — quantity, spacing and grouping by material
P5: provides: slot map — colour and filament slot for every body and face
U1: uses A-KERN-1 — bounding boxes and tessellation
U2: uses A-EVAL-1 — the bodies to print
U3: uses A-PROF-1 — build volume, slots and limits of the printer
K1: A body larger than the build volume MUST be flagged and MUST NOT be placed on a plate
K2: Packed bodies MUST stay inside the build volume and MUST NOT overlap
K3: Packing the same bodies with the same settings MUST give the same plates
