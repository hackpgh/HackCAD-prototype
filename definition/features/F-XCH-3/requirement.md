---
id: F-XCH-3
title: STEP import/export; mesh references
status: active
version: 0.2.0
rev: 0
page: FEAT.XCH
slot: features
order: 3
source: [SRC-15#p2, SRC-15#p18, SRC-15#p52, SRC-18#p28]
requires: [F-FEAT-1]
hash: ea18383be4d5
pins: [definition@0.3.1]
---

G1: Members can bring in work from Fusion and Blender and hand precise parts to others.
C1: STEP parts and assemblies can be brought in and sent out with exact geometry (EX-2). Must.
C2: STL, OBJ and 3MF meshes can be brought in as references, to fit precise parts to them (EX-2). Must.
C3: Imported STEP bodies can be changed further, but their original history is not brought over (EX-2). Must.
AC1: A STEP part exported from HackCAD and brought back has the same volume to within 0.001 % and the same number of faces (UC-1).
AC2: A STEP file in inches comes in at its true size in a millimetre project (UC-1).
AC3: A STEP assembly comes in with its part names and positions (UC-1).
AC4: A Blender mesh can be seen and built around, and is never exported or listed as something to make (UC-2).
AC5: A file that cannot be read leaves the project unchanged and says why (UC-1).
