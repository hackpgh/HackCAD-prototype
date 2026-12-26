---
id: A-PROF-1.CR-2
target: A-PROF-1
kind: revision
version: pending
date: 2026-12-26
issue: "#75"
summary: "as built (#75): cut from stock with grain, live arrow, and kerf and grain from the space's saw profile"
from: 8b5b0f9772cd
to: 432de869b75a
---

## Clauses

@ P6 insert after P5
+ provides: saw profiles — the kerf and whether parts keep their grain direction on the sheet, built in and changed by a space

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
+A saw profile holds the kerf and whether parts keep their grain direction. A space's profile takes the place of the shipped one with the same ID as a whole, not field by field (#75).
+
 Adding a project type or a machine is therefore a data file, not code.
```
