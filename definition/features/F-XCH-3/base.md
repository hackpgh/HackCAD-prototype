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
pins: [definition@0.8.0]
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
<!-- file: prose.md -->
**Problem.** Members have years of parts in Fusion and sculpted shapes in Blender. Leaving those behind would keep them from changing tools.

**Change.** STEP parts and assemblies can be brought in and sent out with exact geometry, names and positions, at true size whatever units the file uses. An imported body can be cut, filleted and extended like any other, but the history of how it was made is not in a STEP file, so it arrives as a single step. STL, OBJ and 3MF meshes come in as references: members fit precise parts around them, and they are never exported or listed as something to make. A file that cannot be read changes nothing and gives the reason.

**Done when.** A part sent out and brought back has the same volume (within 0.001 %, assumed) and number of faces; an inch file is the right size in a millimetre project; an assembly keeps its names and positions; and a mesh reference never appears in an export or parts list.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Move a part from Fusion
---

**Actor:** Member leaving Fusion. **Precondition:** The part was saved as a STEP file.

**Goal:** Keep using and changing the part in HackCAD.

**Outcome:** The part is in the project at true size and can be modified.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Fit a bracket to a sculpted shape
---

**Actor:** Member who models in Blender. **Precondition:** The sculpted shape was saved as an STL, OBJ or 3MF file.

**Goal:** Design a precise part that fits it.

**Outcome:** The new part is shaped around the reference, and only the new part is exported.
