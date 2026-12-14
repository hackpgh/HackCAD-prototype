---
id: R-TYPE-002.CR-2
target: R-TYPE-002
kind: correction
version: 0.4.5
date: 2026-12-14
issue: "#8"
summary: "as built (#8): the notice is tested in the app"
from: b8845ec1d26f
to: 0be6c850ed91
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-GoogleTest, core.
+Qt Test, shell.
 
@@ -10,2 +10,2 @@
 **When** it is opened without the space folder, saved, and opened with the folder again.
-**Then** it opens as 3D print with one notice, its model is unchanged, and at the end it is `jewelry` again.
+**Then** it opens as 3D print with one notice, which names the missing type and says that the project keeps it; its model is unchanged, and at the end it is `jewelry` again.
```
