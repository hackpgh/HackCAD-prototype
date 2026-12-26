---
id: R-LIB-019.CR-1
target: R-LIB-019
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: A snap places the shape and adds no rule (#354)
from: c8ec7f1f0564
to: 6020d24994d5
---

## Clauses

@ meta.source
- [F-SKT-13.C1, F-SKT-13.C2, F-SKT-13.C3, F-SKT-13.C5, F-SKT-13.C6, F-SKT-13.C7, F-SKT-13.AC3, F-SKT-13.AC5, F-SKT-13.AC6, F-SKT-13.AC7, SRC-44]
+ [F-SKT-13.C1, F-SKT-13.C2, F-SKT-13.C3, F-SKT-13.C5, F-SKT-13.C6, F-SKT-13.C7, F-SKT-13.AC3, F-SKT-13.AC5, F-SKT-13.AC6, F-SKT-13.AC7, SRC-44, F-SKT-13.AC8]
@ C11 insert after C10
+ A-DOC-1 MUST NOT add a rule that ties a placed shape to the point or the origin it snapped to: a copy stays free to move and to turn until the member holds it.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -3,3 +3,3 @@
 title: Turning, mirroring and Esc
-verifies: [C3]
+verifies: [C3, C11]
 ---
--- a/prose.md
+++ b/prose.md
@@ -9 +9,3 @@
 - TC-3 (Qt Test): Turning, mirroring and Esc.
+
+Snapping only chooses where the shape is put down. No rule comes with it, so a nut that was snapped to a point can still be dragged away; a member who wants it to stay there adds a Coincident rule.
```
