---
id: F-XCH-1.CR-1
target: F-XCH-1
kind: clarification
version: 0.11.1
date: 2026-12-21
issue: "#307"
summary: "as built: printer profiles and bed check (#48), STL export sheet (#51), STEP exchange, mesh references and damaged stored shapes (#53, #306); criteria made measurable (#307)"
from: 3fbe54a4a649
to: ce04dcafe3df
---

## Clauses

@ meta.requires
- [F-FEAT-1, F-VIEW-1]
+ [F-FEAT-1, F-PRT-1, F-VIEW-1]
@ AC4 edit
~ A body larger than the chosen printer's bed is reported [-before-]{+on+} [-export,-]{+the export sheet+} with{+ both sizes and+} a way to split [-it-]{+it, and exporting stays possible+} (UC-2).
@ AC5 edit
~ Parts that are only references are never in the [-file-]{+file, even when selected+} (UC-1).
@ AC6 insert after AC5
+ Draft, Normal and Fine mesh a curved face to within 0.25, 0.1 and 0.02 mm, and Normal is the default (UC-1).
@ AC7 insert after AC6
+ The sheet opens with Ctrl/Cmd+E for the selected bodies, or every visible body when none is selected, and its preview shows the triangles and the file size, updated within 1 s of a change of quality for 100,000 triangles (UC-1).
@ AC8 insert after AC7
+ A body that is not closed is left out and named with its open edges, the other bodies are still written, and a cancelled or failed export leaves no partial file (UC-1).

## Files

(none)
