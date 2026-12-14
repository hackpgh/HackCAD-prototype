---
id: R-XCH-002
title: Check that meshes are closed
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 2
source: [F-XCH-1.AC3, F-XCH-1.C4, SRC-15#p59, SRC-19#p24]
constrained_by: [A-XCH-1]
design: [DLG-EXPORT-01.S3, DLG-EXPORT-01.I4]
requires: [R-XCH-001]
hash: 69850da634d3
---

C1: A-XCH-1 MUST check every mesh before writing STL or 3MF: each edge belongs to exactly two triangles with opposite directions, and no triangle has an area of zero.
C2: A-XCH-1 MUST join vertices closer than 0.001 mm before the check.
C3: A-XCH-1 MUST NOT write a body that fails, and report its name and the positions of its open edges.
C4: A-XCH-1 MUST still write the other bodies of the same export.
C5: A-UI-1 MUST show the open edges in the viewport on request.
V1: Every tutorial model passes in all three presets.
