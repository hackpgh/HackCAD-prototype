---
id: R-APP-003.CR-2
target: R-APP-003
kind: editorial
version: 0.5.0
date: 2026-12-14
issue: "#146"
summary: "audit 1 (#146): hc_save and hc_open use the .hackcad file; R-APP-003 prose"
from: eced69e5ed3e
to: f382c211c409
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Until the `.hackcad` file exists (R-APP-004), `hc_save` writes the document's JSON text to the path it is given and `hc_open` reads it back; such files are not promised to open later. A message with a field the schema does not name is refused. A context stays after `hc_close`, and `hc_new` or `hc_open` gives it a document again; using it after `hc_destroy` is not detected.
+`hc_save` writes the project as a `.hackcad` file (R-APP-004) and `hc_open` reads it, so a file opens in a later version. A message with a field the schema does not name is refused. A context stays after `hc_close`, and `hc_new` or `hc_open` gives it a document again; using it after `hc_destroy` is not detected.
 
```
