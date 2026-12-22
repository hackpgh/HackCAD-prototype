---
id: F-XCH-4.CR-1
target: F-XCH-4
kind: clarification
version: 0.11.2
date: 2026-12-22
issue: "#320"
summary: "definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320)"
from: 13d8f55f00d5
to: 6b95b03edfb6
---

## Clauses

@ meta.requires
- [F-FEAT-1, F-SKT-2]
+ [F-FEAT-1, F-SKT-2, F-DRW-1]
@ AC3 replace
- An outline with a gap is shown with the gap before the file is written (UC-1).
+ Before a face or sketch is written, the export shows how many contours are closed and how many are open and marks each open one; Join closes gaps up to 1 mm, and a kerf moves cut lines out and holes in by that amount (UC-1).
@ AC6 insert after AC5
+ Each contour is proposed as Cut, Engrave or Leave out, and the choices are remembered for the project (UC-1).
@ AC7 insert after AC6
+ A DXF can be written as R2000 or R12, with Polylines instead of splines for programs that need them, and an SVG is in mm with one group per operation (UC-1).

## Files

(none)
