---
id: R-XCH-006
title: Bring in STEP files
status: active
version: 0.20.8
rev: 2
page: REQ.XCH
slot: reqs
order: 6
source: [F-XCH-3.AC1, F-XCH-3.AC2, F-XCH-3.AC3, F-XCH-3.AC5, F-XCH-3.C1, F-XCH-3.C3, SRC-15#p18, SRC-15#p52]
constrained_by: [A-XCH-1, A-KERN-1, A-DOC-1]
design: [DLG-EXPORT-04, UC-EXPORT-05, FL-EXPORT-03]
requires: [R-APP-004]
hash: a57879029a4c
pins: [specification@0.20.18]
refs: [A-DOC-1, A-EVAL-1, A-KERN-1, A-XCH-1, R-XCH-007]
---

C1: A-XCH-1 MUST read STEP AP203, AP214 and AP242 files and convert their units, so that sizes are true in any project.
C2: A-XCH-1 MUST make one part per distinct product in an assembly, keep product names and colours, and place every occurrence where the file puts it.
C3: A-DOC-1 MUST add the import as one command and one "Import" step per occurrence, in its product's part, so that one undo removes it and later features can be built on it.
C4: A-DOC-1 MUST keep a copy of the imported geometry in the project, so that it opens without the original file.
C5: A-XCH-1 MUST leave the document unchanged and give the reason when a file cannot be read, and report how many faces failed when only some can.
C6: A-XCH-1 MUST read in the background, report progress and stop on cancel within 2 s.
C7: A-KERN-1 MUST try to repair small gaps in imported solids, and mark a body that is still not closed as a surface body.
C8: A-EVAL-1 MUST report the "Import" step as one that cannot be read, open the rest of the project and go on running, when the geometry kept in the project is cut off, altered, too large or made to do harm, also when its checksum fits.
V1: A part exported by R-XCH-007 and brought back has the same volume and face count.
