---
id: M-DOC-1.CR-5
target: M-DOC-1
kind: revision
version: 0.20.9
date: 2026-12-21
issue: "#307"
summary: "as built (#307): F13 geometry, the kept shapes of imported files, was in no entity"
from: 58ce1ec31fbe
to: 0abf7b8fd94e
---

## Clauses

@ F13 insert after F12
+ geometry: map<string, string> · optional — the shapes and meshes that came from files, each as text under the SHA-256 of its content and kept once however many steps use it; only those a step still names are saved, and a step that names one that is not there or cannot be read says so (R-XCH-006 C8)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-One project, stored as one `.hackcad` file. It holds intent only: parameters, parts with their feature lists, assemblies, drawings, jobs and electronics. Shapes are rebuilt from it and are not part of it (SRC-15#p46). The project type is a starting point and can be changed later without changing the model.
+One project, stored as one `.hackcad` file. It holds intent only: parameters, parts with their feature lists, assemblies, drawings, jobs and electronics. Shapes are rebuilt from it and are not part of it (SRC-15#p46), except the shapes that came from imported files, which have no recipe to rebuild them from and are kept as text. The project type is a starting point and can be changed later without changing the model.
```
