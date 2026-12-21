---
id: R-XCH-001
title: Write STL files
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 1
source: [F-XCH-1.AC1, F-XCH-1.AC3, F-XCH-1.C1, F-XCH-1.C2, F-XCH-1.C3, SRC-15#p52]
constrained_by: [A-XCH-1, A-KERN-1]
design: [DLG-EXPORT-01.E3, DLG-EXPORT-01.E4, DLG-EXPORT-01.E5]
hash: 60cc3be0977e
pins: [specification@0.5.0]
---

C1: A-XCH-1 MUST export with a pure function from shapes and options to bytes, with the same bytes for the same input.
C2: A-XCH-1 MUST write binary STL by default and ASCII STL on request.
C3: A-XCH-1 MUST mesh with a largest deviation and angle of 0.25 mm and 30° for Draft, 0.1 mm and 15° for Normal, and 0.02 mm and 5° for Fine, with Normal as the default.
C4: A-XCH-1 MUST write one file per body, or all bodies merged into one file, in their positions in the project.
C5: A-XCH-1 MUST write the numbers in millimetres or inches as chosen, with millimetres as the default.
C6: A-XCH-1 MUST give outward normals and consistent winding to every triangle.
C7: A-XCH-1 MUST report the number of triangles and the file size without writing the file.
V1: The mesh of a cylinder never deviates from it by more than the chosen tolerance.
<!-- file: TC-1.md -->
---
id: TC-1
title: A 20 mm cube
verifies: [C1, C2, C5, C6]
---

GoogleTest, core.

**Given** a 20 mm cube with one corner at the origin.
**When** it is exported twice in binary, once in ASCII and once in inches.
**Then** the two binary files are identical, 684 bytes long, with 12 triangles and a signed volume of 8,000 mm³; the ASCII file begins with `solid` and gives the same triangles; and the inch file spans 0.7874 within 1e-4.
<!-- file: TC-2.md -->
---
id: TC-2
title: Presets on a cylinder
verifies: [C3, C7]
---

GoogleTest, core.

**Given** a cylinder of radius 10 mm and height 20 mm.
**When** it is exported in the three presets, and the counts are requested beforehand.
**Then** no point of a mesh is further from the true surface than 0.25, 0.1 and 0.02 mm; neighbouring facet normals differ by at most 30°, 15° and 5°; the counts rise from Draft to Fine; and the announced counts and sizes equal those of the files.
<!-- file: TC-3.md -->
---
id: TC-3
title: Per body or merged
verifies: [C4]
---

GoogleTest, core.

**Given** two 10 mm cubes, 30 mm apart.
**When** they are exported per body and merged.
**Then** there are two files of 12 triangles and one of 24, and the gap between the cubes is 30 mm both within the merged file and between the coordinates in the two files.
<!-- file: prose.md -->
**Requirement.** STL files are produced by a function with no side effects: the same shapes and options always give the same bytes. Files are binary unless ASCII is asked for. Quality is one of three settings:

| Quality | Largest deviation | Largest angle |
|---|---|---|
| Draft | 0.25 mm | 30° |
| Normal (default) | 0.1 mm | 15° |
| Fine | 0.02 mm | 5° |

Each body gets its own file, or all bodies are merged into one. Positions are those in the project. The numbers are in millimetres or, if chosen, inches. All triangles face outward. The number of triangles and the file size are known before anything is written.

The sources name the presets but not their values; the values above are assumed.

**Rationale.** STL carries no units and no repair information, so size and quality must be right when it is written.

**Verification.** GoogleTest with exact expectations, and an independent mesh checker in CI.
