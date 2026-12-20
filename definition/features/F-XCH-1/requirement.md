---
id: F-XCH-1
title: STL export
status: active
version: 0.2.0
rev: 0
page: FEAT.XCH
slot: features
order: 1
source: [SRC-15#p6, SRC-15#p7, SRC-15#p9, SRC-15#p18, SRC-15#p52, SRC-15#p59, SRC-16#p18]
requires: [F-FEAT-1, F-VIEW-1]
hash: 3fbe54a4a649
pins: [definition@0.10.1]
---

G1: A member gets a mesh file that any slicer opens without repairs, at the right size.
C1: Bodies, parts and whole assemblies can be exported as STL, one file per body or merged (EX-1). Must.
C2: Quality is chosen in plain words (Draft, Normal, Fine), with the number of triangles and the file size shown (EX-1). Must.
C3: The member chooses millimetres or inches for the file. Must.
C4: Every body is checked to be closed before it is written. Must.
AC1: A 20 mm cube exports as a closed mesh of 12 triangles with a volume of 8,000 mm³ (UC-1).
AC2: A project with three selected bodies gives three files named after the bodies, saved beside the project (UC-1).
AC3: The exported mesh is closed and has no bad edges for every tutorial model (UC-1).
AC4: A body larger than the chosen printer's bed is reported before export, with a way to split it (UC-2).
AC5: Parts that are only references are never in the file (UC-1).
