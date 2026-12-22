---
id: UC-EXPORT-01
title: Export bodies to STL
status: active
version: 0.1.0
rev: 0
maturity: draft
area: EXPORT
serves: [F-XCH-1]
realizes: [F-XCH-1.UC-1, F-XCH-1.UC-2]
satisfies: [F-XCH-1.AC1, F-XCH-1.AC2, F-XCH-1.AC4, F-XCH-1.AC5]
persona: [all]
screens: [DLG-EXPORT-01]
flow: FL-EXPORT-01
source: [SRC-15#p9, SRC-16#p18]
hash: fee623b14f21
pins: [definition@0.11.2, design@0.16.15]
---

G1: Get files that the slicer opens at the right size without repairs.
P1: The project has a finished body.
T1: The member selects the bodies to print, or none for all of them, and presses Ctrl/Cmd+E.
S1: In DLG-EXPORT-01 the member chooses "STL"; "One file per body" is on.
S2: The member chooses "Normal" and reads the triangle count and file size.
S3: The member clicks "Export"; the files are saved beside the project.
X1: S1 — a body is larger than the bed → "Split for printing" opens the split tool
X2: S3 — a body is not closed → it is named and not exported; the others are
X3: S3 — files with those names exist → replace them or keep both
O1: One closed mesh per body, named after the project and the body.
