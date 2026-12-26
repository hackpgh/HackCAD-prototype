---
id: R-XCH-007
title: Send out STEP files
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 7
source: [F-XCH-3.AC1, F-XCH-3.C1, SRC-15#p18, SRC-15#p52]
constrained_by: [A-XCH-1, A-KERN-1]
design: [DLG-EXPORT-01.E2]
requires: [R-XCH-006]
hash: 8d7b3f5446c2
pins: [specification@0.21.1]
---

C1: A-XCH-1 MUST write parts and assemblies as STEP AP242 by default, or AP214 when chosen, in millimetres.
C2: A-XCH-1 MUST write exact surfaces, not facets.
C3: A-XCH-1 MUST write each part once and each occurrence with its position, name and colour.
C4: A-XCH-1 MUST leave out reference bodies.
C5: A-XCH-1 MUST write cosmetic threads as plain cylinders, and report how many there were.
V1: Export followed by import gives the same volume, face count and names.
