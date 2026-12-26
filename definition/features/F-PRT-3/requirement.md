---
id: F-PRT-3
title: "Print prep: orient, supports, plate packing"
status: active
version: 0.2.0
rev: 0
page: FEAT.PRT
slot: features
order: 3
source: [SRC-15#p19, SRC-15#p28, SRC-19#p23, SRC-22#p13, SRC-24#p23, SRC-25#p16, SRC-27#p23]
requires: [F-PRT-1, F-PRT-2]
hash: 43d11c6dc140
pins: [definition@0.12.1]
---

G1: Laying parts on the bed the wrong way gives rough surfaces, needless supports and weak parts, and arranging many copies by hand in a slicer is slow.
C1: Must: the app proposes how to lay each body on the bed, flat side down (P3-1).
C2: Should: candidate orientations can be compared side by side by surface finish and by how much support they need (UF-62).
C3: Must: overhangs that need support are shown on the model before export (P3-1).
C4: Must: bodies are arranged on plates by quantity, and a new plate is started when one is full (P3-1).
C5: Must: bodies in different materials are kept on different plates.
AC1: A member lays out the two halves of a split body and neither needs support (UC-1) (SRC-24#p23, step 22).
AC2: Overhangs steeper than 45° are shown in red; a 45° underside is not (UC-1) (SRC-24#p23, step 22; SRC-25#p10, step 9).
AC3: Six bins in four sizes and a baseplate are laid out on no more than three Prusa MK4 plates, in the quantities of the variant table (UC-2) (SRC-25#p16, step 15).
AC4: A project with PETG and PLA bodies never mixes the two on one plate (UC-2) (SRC-27#p23, step 22).
AC5: For one body, at least two orientations are offered side by side, each with its finish and its support, and the member's choice is kept (UC-1) (SRC-19#p23, step 20).
N1: Support structures are made by the slicer; HackCAD only shows where they will be needed.
