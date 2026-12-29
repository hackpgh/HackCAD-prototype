---
id: R-DRW-008.CR-3
target: R-DRW-008
kind: correction
version: pending
date: 2026-12-28
issue: 86
summary: "as built (#86): the depth of a blind tapped hole is that of its thread"
from: 60e8bc79193a
to: e429c61e3b73
---

## Clauses

@ C4 edit
~ A-DRW-1 MUST write "THRU" as the depth of a through hole and the depth of the full diameter for a blind {+one, of the thread for a tapped +}one.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The hole table lists every hole that opens towards the chosen view: its tag, X and Y, size and depth. Holes of the same size and type share a letter and are numbered, A1, A2, B1, from the smallest size up, then left to right and bottom to top. X and Y are measured from the lower left corner of the part, or another point the member picks; that point is marked 0,0. A hole right through says THRU. Tags stand beside their holes. When a hole moves or changes, its row follows; unchanged holes keep their tags, so notes made in the shop stay valid, and the tag of a hole that is gone is not used again. A view without holes gets a message. Each flat view can have one table; sections, details and isometric views have none.
+**Requirement.** The hole table lists every hole that opens towards the chosen view: its tag, X and Y, size and depth. Holes of the same size and type share a letter and are numbered, A1, A2, B1, from the smallest size up, then left to right and bottom to top. X and Y are measured from the lower left corner of the part, or another point the member picks; that point is marked 0,0. A hole right through says THRU; a blind tapped hole gives the depth of its thread. Tags stand beside their holes. When a hole moves or changes, its row follows; unchanged holes keep their tags, so notes made in the shop stay valid, and the tag of a hole that is gone is not used again. A view without holes gets a message. Each flat view can have one table; sections, details and isometric views have none.
 
```
