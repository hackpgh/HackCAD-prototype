---
id: F-XCH-1
title: STL export
status: active
version: 0.11.1
rev: 1
page: FEAT.XCH
slot: features
order: 1
source: [SRC-15#p6, SRC-15#p7, SRC-15#p9, SRC-15#p18, SRC-15#p52, SRC-15#p59, SRC-16#p18]
requires: [F-FEAT-1, F-PRT-1, F-VIEW-1]
hash: ce04dcafe3df
pins: [definition@0.11.2]
refs: [UC-1, UC-2]
---

G1: A member gets a mesh file that any slicer opens without repairs, at the right size.
C1: Bodies, parts and whole assemblies can be exported as STL, one file per body or merged (EX-1). Must.
C2: Quality is chosen in plain words (Draft, Normal, Fine), with the number of triangles and the file size shown (EX-1). Must.
C3: The member chooses millimetres or inches for the file. Must.
C4: Every body is checked to be closed before it is written. Must.
AC1: A 20 mm cube exports as a closed mesh of 12 triangles with a volume of 8,000 mm³ (UC-1).
AC2: A project with three selected bodies gives three files named after the bodies, saved beside the project (UC-1).
AC3: The exported mesh is closed and has no bad edges for every tutorial model (UC-1).
AC4: A body larger than the chosen printer's bed is reported on the export sheet with both sizes and a way to split it, and exporting stays possible (UC-2).
AC5: Parts that are only references are never in the file, even when selected (UC-1).
AC6: Draft, Normal and Fine mesh a curved face to within 0.25, 0.1 and 0.02 mm, and Normal is the default (UC-1).
AC7: The sheet opens with Ctrl/Cmd+E for the selected bodies, or every visible body when none is selected, and its preview shows the triangles and the file size, updated within 1 s of a change of quality for 100,000 triangles (UC-1).
AC8: A body that is not closed is left out and named with its open edges, the other bodies are still written, and a cancelled or failed export leaves no partial file (UC-1).
