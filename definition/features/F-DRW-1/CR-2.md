---
id: F-DRW-1.CR-2
target: F-DRW-1
kind: additive
version: pending
date: 2026-12-25
issue: 342
summary: "views added later, notes and pictures of the sheets (#342, #343, #345, SRC-45)"
from: cdf65cdfb9f7
to: cea0f09e7310
---

## Clauses

@ meta.source
- [SRC-15#p11, SRC-15#p18, SRC-15#p41, SRC-16#p17, SRC-20#p16, SRC-20#p17]
+ [SRC-45, SRC-15#p11, SRC-15#p18, SRC-15#p41, SRC-16#p17, SRC-20#p16, SRC-20#p17]
@ C7 insert after C6
+ Should: views can be added to a sheet later, also from the sides that a new sheet leaves out (SRC-45).
@ C8 insert after C7
+ Should: a member can write notes on a sheet, also ones that point at an edge of the part (SRC-45).
@ C9 insert after C8
+ Should: the sheets of a project can be told apart by their pictures (SRC-45).
@ AC8 insert after AC7
+ A back view added to a sheet of a bracket is lined up with the views that are there, is at their scale, and follows the part like them (UC-1). (SRC-45)
@ AC9 insert after AC8
+ The note "Break sharp edges" pointing at an edge is on the sheet and in its PDF, and points at the same edge after the part has changed (UC-1, UC-2). (SRC-45)
@ AC10 insert after AC9
+ In a project with two sheets, the list shows a small picture of each, and the picture of a changed sheet is brought up to date (UC-2). (SRC-45)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 **Change.** HackCAD makes the sheet from the model: pick the paper and the projection, and the front, top, right and isometric views are placed, to scale, with hidden edges dashed. Parts worked from both faces, like the router table top, get a top and a bottom view instead. Members add a dimension by clicking an edge. When the model changes, the sheet changes with it; a dimension that lost its edge is marked for a look, never dropped in silence. The title block fills itself in.
+
+**Adding to a sheet (SRC-45).** A new sheet has the views most parts need. Any other side can be added later, and what no dimension can say is written as a note, which may point at an edge. Small pictures in the list show which sheet is which.
```
