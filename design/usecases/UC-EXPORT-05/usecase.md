---
id: UC-EXPORT-05
title: Bring in a part or a mesh
status: active
version: 0.16.5
rev: 1
maturity: draft
area: EXPORT
serves: [F-XCH-3]
realizes: [F-XCH-3.UC-1, F-XCH-3.UC-2]
satisfies: [F-XCH-3.AC1, F-XCH-3.AC2, F-XCH-3.AC3, F-XCH-3.AC4, F-XCH-3.AC5]
persona: [all]
screens: [DLG-EXPORT-04, DLG-EXPORT-05]
flow: FL-EXPORT-03
source: [SRC-15#p18, SRC-15#p2]
hash: 29e2444e305a
pins: [definition@0.11.1, design@0.16.6]
refs: [DLG-EXPORT-04, DLG-EXPORT-05]
---

G1: Keep using earlier work from Fusion or Blender.
P1: A project is open and the member has the file.
T1: The member drops the file on the viewport or chooses File ▸ Import.
S1: DLG-EXPORT-04 shows the size the file will have.
S2: For a STEP file the member chooses "Part" or "Reference"; a mesh is always a reference.
S3: The member clicks "Import"; the part appears at true size.
X1: S1 — the size looks wrong for a mesh → the member changes the file's units
X2: S1 — the file cannot be read → the reason is shown and nothing is added
X3: S3 — a reference stands in the wrong place → the member moves it with DLG-EXPORT-05
O1: The part or reference is in the project, and the import can be undone.
