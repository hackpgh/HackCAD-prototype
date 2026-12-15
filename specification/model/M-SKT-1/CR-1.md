---
id: M-SKT-1.CR-1
target: M-SKT-1
kind: correction
version: 0.8.11
date: 2026-12-15
issue: "#14"
summary: "as built (#14): what the sketch is attached to, how a lost face returns or never is replaced, faces without a name are refused, and S with nothing selected lets the next click pick"
from: 1be6ed24e564
to: 9584a87a9b18
---

## Clauses

@ F2 replace
- attachment: Attachment — persistent face name or plane, plus the orientation rule and origin
+ attachment: Attachment — an origin plane with an optional offset, a datum plane, or the feature and persistent name of a face, with the touching point on a curved one; origin and axes follow from it and are not stored
@ F8 insert after F7
+ lastPlane: Plane · optional — where the sketch lay last; present only while its face is lost
@ F9 insert after F8
+ onto: FaceReference · optional — the curved face a projected sketch is meant for

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 A sketch can be used again elsewhere in three ways: as a Copy, which is independent; Linked, which follows its source and cannot be edited there; or as a Reference overlay, which can be snapped to but is never exported. An interface sketch belongs to a joint and shapes both parts (SRC-15#p46, SRC-15#p48).
+
+The attachment says what the sketch lies on, never where that is. While its face is lost, the sketch also keeps the plane it lay on last, so that it can be shown and found again. A projected sketch keeps the curved face it is meant for; the features that wrap or project the drawing use it.
```
