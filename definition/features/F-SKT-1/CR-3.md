---
id: F-SKT-1.CR-3
target: F-SKT-1
kind: additive
version: 0.6.0
date: 2026-12-18
issue: 244
summary: "SRC-38 (#244): an origin plane is offered by name when nothing, or a body, is selected (AC9)"
from: 20385fb421c7
to: 37d4d2bc2eb0
---

## Clauses

@ AC9 insert after AC8
+ With nothing selected, or with a body selected, in a project whose boards hide the origin planes, starting a sketch offers the Top, Front and Right planes by name, and choosing Front starts the sketch on the Front plane (UC-1). (SRC-38)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-**Change.** Any flat face can be drawn on: one of your own body, of another body, or of a bought part such as a motor or a rail. So can the Top, Front and Right planes. The sketch's origin is at the centre of the face, the view turns to face it, and the sketch follows the face when an earlier size changes. If the face disappears, the sketch is kept and flagged, never deleted.
+**Change.** Any flat face can be drawn on: one of your own body, of another body, or of a bought part such as a motor or a rail. So can the Top, Front and Right planes, which can be chosen by name when nothing is selected, even where the model hides them. The sketch's origin is at the centre of the face, the view turns to face it, and the sketch follows the face when an earlier size changes. If the face disappears, the sketch is kept and flagged, never deleted.
 
```
