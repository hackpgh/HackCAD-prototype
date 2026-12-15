---
id: M-SKT-1.CR-2
target: M-SKT-1
kind: correction
version: 0.10.1
date: 2026-12-15
issue: "#168"
summary: "audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8"
from: 9584a87a9b18
to: 46680984961e
---

## Clauses

@ F10 insert after F9
+ lastEntity: int · optional — the highest number of an entity ever given in this sketch, kept only when it is higher than the highest number present, so that the number of a removed entity is not given out again
@ F11 insert after F10
+ lastConstraint: int · optional — the same for constraints
@ I5 insert after I4
+ The ID of a removed entity or constraint MUST NOT be given to another one, also after saving and opening

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 The attachment says what the sketch lies on, never where that is. While its face is lost, the sketch also keeps the plane it lay on last, so that it can be shown and found again. A projected sketch keeps the curved face it is meant for; the features that wrap or project the drawing use it.
+
+The highest numbers ever given to an entity and to a constraint are saved when they are higher than any that is left, so that a number that was freed by a deletion is never given out again, also after the file is opened.
```
