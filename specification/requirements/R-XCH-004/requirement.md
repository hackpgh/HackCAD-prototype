---
id: R-XCH-004
title: Write 3MF with colours and slots
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 4
source: [F-XCH-2.AC3, F-XCH-2.C1, F-XCH-2.C2, SRC-15#p52, SRC-24#p22]
constrained_by: [A-XCH-1, M-BODY-1, M-PRT-1]
design: [DLG-EXPORT-01.E2, UC-EXPORT-03]
requires: [R-XCH-002]
hash: 019eeaac6a25
pins: [specification@0.20.9]
---

C1: A-XCH-1 MUST write valid 3MF in millimetres with one object per body, carrying the body's name.
C2: A-XCH-1 MUST write each body's filament slot and colour, and slot 1 for a body without one.
C3: A-XCH-1 MUST write a face's own slot and colour for the triangles of that face, without making it a separate object.
C4: A-XCH-1 MUST write the slots in the form that the chosen slicer reads, Bambu Studio or PrusaSlicer.
C5: A-XCH-1 MUST write colours in the standard 3MF materials form as well, so that other programs show them.
C6: A-XCH-1 MUST write the project name and the app version into the file's metadata, and no path or member name.
V1: Reading the file back gives the same bodies, slots and colours.
