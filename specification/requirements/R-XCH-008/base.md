---
id: R-XCH-008
title: Meshes as references
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 8
source: [F-XCH-3.AC4, F-XCH-3.AC5, F-XCH-3.C2, SRC-15#p18, SRC-16#p9, SRC-15#p51]
constrained_by: [A-XCH-1, A-DOC-1, A-REND-1]
design: [DLG-EXPORT-04.E2, DLG-EXPORT-04.E3, DLG-EXPORT-04.S4, DLG-EXPORT-04.S5]
requires: [R-XCH-006]
hash: 36a8f14431de
pins: [specification@0.17.2]
---

C1: A-XCH-1 MUST read binary and ASCII STL, OBJ and 3MF meshes of up to 2 million triangles.
C2: A-DOC-1 MUST add a mesh only as a reference body, stored in the project.
C3: A-UI-1 MUST ask for the units of an STL or OBJ file, suggest millimetres and show the resulting size before import; 3MF units are read from the file.
C4: A-REND-1 MUST draw a reference in neutral grey at 40 % opacity with a lock icon in the tree.
C5: A-DOC-1 MUST allow a reference mesh to be moved, hidden and removed, and refuse to cut, join or fillet it, with a reason.
C6: A-UI-1 MUST let new sketches and features snap to the mesh's vertices.
C7: A-XCH-1 MUST leave reference meshes out of every export and parts list.
V1: A part built around a Blender mesh exports without the mesh.
<!-- file: TC-1.md -->
---
id: TC-1
title: Formats, units and size
verifies: [C1, C2, C3]
---

GoogleTest, core; the question is checked with Qt Test.

**Given** a 25.4-unit cube as binary STL, ASCII STL and OBJ, and as 3MF in inches with the size 1.
**When** each is imported, the first as millimetres and as inches; and a mesh of 2.1 million triangles is tried.
**Then** the first measures 25.4 mm or 645.16 mm, and the question showed that size; the 3MF cube measures 25.4 mm without a question; each is a reference body; and the last is refused with its size and the limit.
<!-- file: TC-2.md -->
---
id: TC-2
title: Look and limits
verifies: [C4, C5, C6]
---

Qt Test, shell.

**Given** an imported mesh.
**When** it is displayed, moved by 10 mm, selected and given a fillet; and a sketch line is drawn to one of its corners.
**Then** it is grey at 40 ± 2 % opacity with a lock icon; it moves; the fillet is refused with "References can't be changed"; and the line ends exactly on the corner.
<!-- file: TC-3.md -->
---
id: TC-3
title: Never exported
verifies: [C7]
---

GoogleTest, core.

**Given** a bracket and a reference mesh, both selected.
**When** STL, 3MF and STEP are exported and the parts list is made.
**Then** each contains the bracket only.
<!-- file: prose.md -->
**Requirement.** STL, OBJ and 3MF meshes of up to 2 million triangles (limit assumed) come in as reference bodies. STL and OBJ files do not say which units they use, so the app asks, suggests millimetres and shows the resulting size. A reference is grey and 40 % opaque with a lock icon. It can be moved, hidden and removed, but not cut, joined or filleted; trying gives a reason. Sketches and features can snap to its points (assumed, so that parts can be fitted to it). It is stored in the project, and never exported or listed as something to make.

**Rationale.** Members sculpt in Blender and need precise parts that fit the sculpture (SRC-15#p2).

**Verification.** GoogleTest and Qt Test with small meshes.
