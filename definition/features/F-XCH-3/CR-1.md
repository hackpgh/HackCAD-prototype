---
id: F-XCH-3.CR-1
target: F-XCH-3
kind: clarification
version: 0.11.1
date: 2026-12-21
issue: "#307"
summary: "as built: printer profiles and bed check (#48), STL export sheet (#51), STEP exchange, mesh references and damaged stored shapes (#53, #306); criteria made measurable (#307)"
from: ea18383be4d5
to: 4f05c5a020d0
---

## Clauses

@ meta.requires
- [F-FEAT-1]
+ [F-FEAT-1, F-XCH-1]
@ C1 edit
~ STEP parts and assemblies {+(AP203, AP214 and AP242) +}can be brought [-in-]{+in,+} and sent out{+ as AP242 or AP214,+} with exact geometry (EX-2). Must.
@ C2 edit
~ STL, [-OBJ-]{+OBJ, 3MF+} and [-3MF-]{+STEP+} [-meshes-]{+files+} can be brought in as references,{+ drawn grey and locked,+} to fit precise parts to them (EX-2). Must.
@ AC4 replace
- A Blender mesh can be seen and built around, and is never exported or listed as something to make (UC-2).
+ A Blender mesh of up to 2 million triangles comes in as a grey reference at 40 % opacity, sketch points snap to its vertices within 6 px, it can be moved, hidden and removed, and it is in no export and no parts list (UC-2).
@ AC5 replace
- A file that cannot be read leaves the project unchanged and says why (UC-1).
+ A file that cannot be read, or a damaged one, leaves the project with no new step and says why, and the app keeps running because every file is read in a second process; a cancel stops the read within 2 s (UC-1).
@ AC6 insert after AC5
+ A project whose stored imported shape is cut off or altered opens, with that Import step marked as one that cannot be read and the rest of the project working (UC-1).
@ AC7 insert after AC6
+ A STEP assembly with the same part twice comes in with one part used in two places, and a repeated part is written once on export (UC-1).

## Files

(none)
