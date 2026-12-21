---
id: R-XCH-001.CR-1
target: R-XCH-001
kind: correction
version: 0.20.5
date: 2026-12-21
issue: "#51"
summary: "as built (#51): STL export with preview and body checks; 3MF, STEP, sketch and sheet formats and opening in a slicer follow with their own issues"
from: 60cc3be0977e
to: 4c28aa9ea60f
---

## Clauses

@ C2 edit
~ A-XCH-1 MUST write binary STL by default and ASCII STL on [-request.-]{+request; the request is an option of the core, and the export sheet has no control for it.+}
@ C3 edit
~ A-XCH-1 MUST mesh with a largest deviation and angle of 0.25 mm and 30° for Draft, 0.1 mm and 15° for Normal, and 0.02 mm and 5° for Fine, with Normal as the [-default.-]{+default; the finished mesh is measured on curved faces and meshed again more finely where it is over, and only slivers where a face runs to a point keep a larger angle.+}
@ C4 edit
~ A-XCH-1 MUST write one file per body, or all bodies merged into one file, in their positions in the [-project.-]{+project; the merged file has the project's name alone.+}
@ C7 edit
~ A-XCH-1 MUST report the number of triangles and the file size without writing the [-file.-]{+file, in binary by arithmetic from the number of triangles and in ASCII by making the bytes.+}

## Files

(none)
