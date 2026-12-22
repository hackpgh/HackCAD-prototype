---
id: R-APP-004.CR-2
target: R-APP-004
kind: correction
version: 0.20.11
date: 2026-12-21
issue: "#55"
summary: "as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template)"
from: aca712b7521d
to: 0c3fc0318f78
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-Not covered yet: there are no library parts. What is tested is that an entry in `library/` stays in the file when the project is opened, changed and saved. The whole case comes with R-LIB-004.
+The template is kept with `library::keep`, as an insert will; the library's own test `library_kept.a_project_opens_without_its_library_folder` runs this case.
```
