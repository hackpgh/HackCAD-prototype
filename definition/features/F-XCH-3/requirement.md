---
id: F-XCH-3
title: STEP import/export; mesh references
status: active
version: 0.11.1
rev: 1
page: FEAT.XCH
slot: features
order: 3
source: [SRC-15#p2, SRC-15#p18, SRC-15#p52, SRC-18#p28]
requires: [F-FEAT-1, F-XCH-1]
hash: 4f05c5a020d0
pins: [definition@0.8.0]
refs: [UC-1, UC-2]
---

G1: Members can bring in work from Fusion and Blender and hand precise parts to others.
C1: STEP parts and assemblies (AP203, AP214 and AP242) can be brought in, and sent out as AP242 or AP214, with exact geometry (EX-2). Must.
C2: STL, OBJ, 3MF and STEP files can be brought in as references, drawn grey and locked, to fit precise parts to them (EX-2). Must.
C3: Imported STEP bodies can be changed further, but their original history is not brought over (EX-2). Must.
AC1: A STEP part exported from HackCAD and brought back has the same volume to within 0.001 % and the same number of faces (UC-1).
AC2: A STEP file in inches comes in at its true size in a millimetre project (UC-1).
AC3: A STEP assembly comes in with its part names and positions (UC-1).
AC4: A Blender mesh of up to 2 million triangles comes in as a grey reference at 40 % opacity, sketch points snap to its vertices within 6 px, it can be moved, hidden and removed, and it is in no export and no parts list (UC-2).
AC5: A file that cannot be read, or a damaged one, leaves the project with no new step and says why, and the app keeps running because every file is read in a second process; a cancel stops the read within 2 s (UC-1).
AC6: A project whose stored imported shape is cut off or altered opens, with that Import step marked as one that cannot be read and the rest of the project working (UC-1).
AC7: A STEP assembly with the same part twice comes in with one part used in two places, and a repeated part is written once on export (UC-1).
