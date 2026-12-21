---
id: R-XCH-001
title: Write STL files
status: active
version: 0.20.5
rev: 1
page: REQ.XCH
slot: reqs
order: 1
source: [F-XCH-1.AC1, F-XCH-1.AC3, F-XCH-1.C1, F-XCH-1.C2, F-XCH-1.C3, SRC-15#p52]
constrained_by: [A-XCH-1, A-KERN-1]
design: [DLG-EXPORT-01.E3, DLG-EXPORT-01.E4, DLG-EXPORT-01.E5]
hash: 4c28aa9ea60f
pins: [specification@0.20.9]
refs: [A-XCH-1]
---

C1: A-XCH-1 MUST export with a pure function from shapes and options to bytes, with the same bytes for the same input.
C2: A-XCH-1 MUST write binary STL by default and ASCII STL on request; the request is an option of the core, and the export sheet has no control for it.
C3: A-XCH-1 MUST mesh with a largest deviation and angle of 0.25 mm and 30° for Draft, 0.1 mm and 15° for Normal, and 0.02 mm and 5° for Fine, with Normal as the default; the finished mesh is measured on curved faces and meshed again more finely where it is over, and only slivers where a face runs to a point keep a larger angle.
C4: A-XCH-1 MUST write one file per body, or all bodies merged into one file, in their positions in the project; the merged file has the project's name alone.
C5: A-XCH-1 MUST write the numbers in millimetres or inches as chosen, with millimetres as the default.
C6: A-XCH-1 MUST give outward normals and consistent winding to every triangle.
C7: A-XCH-1 MUST report the number of triangles and the file size without writing the file, in binary by arithmetic from the number of triangles and in ASCII by making the bytes.
V1: The mesh of a cylinder never deviates from it by more than the chosen tolerance.
