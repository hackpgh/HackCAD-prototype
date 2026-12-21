---
id: R-XCH-006
title: Bring in STEP files
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 6
source: [F-XCH-3.AC1, F-XCH-3.AC2, F-XCH-3.AC3, F-XCH-3.AC5, F-XCH-3.C1, F-XCH-3.C3, SRC-15#p18, SRC-15#p52]
constrained_by: [A-XCH-1, A-KERN-1, A-DOC-1]
design: [DLG-EXPORT-04, UC-EXPORT-05, FL-EXPORT-03]
requires: [R-APP-004]
hash: f5e7d2beecd2
pins: [specification@0.12.6]
---

C1: A-XCH-1 MUST read STEP AP203, AP214 and AP242 files and convert their units, so that sizes are true in any project.
C2: A-XCH-1 MUST make one part per distinct product in an assembly, keep product names and colours, and place every occurrence where the file puts it.
C3: A-DOC-1 MUST add the import as one command and one "Import" step per part, so that one undo removes it and later features can be built on it.
C4: A-DOC-1 MUST keep a copy of the imported geometry in the project, so that it opens without the original file.
C5: A-XCH-1 MUST leave the document unchanged and give the reason when a file cannot be read, and report how many faces failed when only some can.
C6: A-XCH-1 MUST read in the background, report progress and stop on cancel within 2 s.
C7: A-KERN-1 MUST try to repair small gaps in imported solids, and mark a body that is still not closed as a surface body.
V1: A part exported by R-XCH-007 and brought back has the same volume and face count.
<!-- file: TC-1.md -->
---
id: TC-1
title: Units and editing
verifies: [C1, C3, C4]
---

GoogleTest, core.

**Given** a STEP file of a 1 × 2 × 3 in block that declares inches, and a project in mm.
**When** it is imported, a 5 mm hole is cut through the 1 in direction, the project is saved, the STEP file is deleted, the project is reopened, and Undo runs twice in the original session.
**Then** the block measures 25.4 × 50.8 × 76.2 mm; the volume drops by 498.7 mm³ within 0.1; the reopened project has the same volume; and after the two undos the document equals the empty one.
<!-- file: TC-2.md -->
---
id: TC-2
title: An assembly
verifies: [C2]
---

GoogleTest, core.

**Given** a STEP assembly "Bracket assy" with one "Plate" (blue) and four occurrences of "M3 screw".
**When** it is imported.
**Then** there are two distinct parts with these names, the plate is blue, and five bodies or instances stand at the file's positions within 0.001 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Files that fail
verifies: [C5, C6, C7]
---

GoogleTest, core.

**Given** a text file renamed `.step`; a file cut off half-way; a file in which one face of a cube has an unsupported surface; a 200 MB file; and a cube with a gap of 0.005 mm between two faces, and one with a missing face.
**When** each is imported, and the large one is cancelled after 1 s.
**Then** the first two give a reason and no change; the third reports "1 of 6 faces"; the cancel takes at most 2 s and changes nothing; the gap is repaired to a solid; and the last is marked as a surface body.
<!-- file: prose.md -->
**Requirement.** STEP files (AP203, AP214 and AP242) come in at true size, whatever units they use. An assembly becomes one part per distinct product, with names and colours, and each occurrence is placed as in the file. The import is a single step that can be undone, and new features can be built on the part; its original history is not in the file. The geometry is stored in the project, so the original file is no longer needed. A file that cannot be read changes nothing and gives the reason; if only some faces fail, their number is reported and the member decides. Reading happens in the background and can be cancelled. Small gaps are repaired; a body that stays open is marked as a surface.

Until assemblies exist (stage S12), the occurrences are separate bodies at their positions. After that they become instances. AP203 is assumed, because many older files use it.

**Rationale.** Members move from Fusion with STEP geometry; their feature history is not needed (EX-2).

**Verification.** GoogleTest with sample files.
