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
<!-- file: TC-1.md -->
---
id: TC-1
title: Good and bad meshes
verifies: [C1, C2, C3, C4]
---

GoogleTest, core.

**Given** a closed cube "Good"; a cube "Holed" with one triangle removed; a cube "Flipped" with one triangle turned round; and a cube "Gap" whose vertices on one face are 0.0005 mm off.
**When** they are exported together.
**Then** files are written for "Good" and "Gap" only; "Holed" is reported with 3 open edges and their positions; and "Flipped" is reported.
<!-- file: TC-2.md -->
---
id: TC-2
title: Tutorial models
verifies: [C1]
---

CI, core, with a mesh checker that shares no code with the exporter.

**Given** the finished models of the 3D print tutorials available at this stage.
**When** every printed body is exported in each preset and read by the checker.
**Then** the checker reports 0 disconnected edges, 0 degenerate facets and 0 reversed normals for every file.
<!-- file: TC-3.md -->
---
id: TC-3
title: Show me
verifies: [C5]
---

Qt Test, shell.

**Given** the export sheet reporting "Holed".
**When** "Show me" is clicked.
**Then** the sheet closes, the view frames the hole, and three edges are red and thick with a warning triangle.
<!-- file: prose.md -->
**Requirement.** Before an STL or 3MF file is written, each body's mesh is checked: every edge must be shared by exactly two triangles that face the same way round, and no triangle may be empty. Points closer than 0.001 mm are joined first. A body that fails is named and not written, and its open edges can be shown in the view. The other bodies are still exported.

**Rationale.** Holes in a mesh show up in the slicer or on the printer, when it costs an evening.

**Verification.** GoogleTest, an independent mesh checker in CI, and the corpus of tutorial models.
