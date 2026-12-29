---
id: A-PROF-1.CR-4
target: A-PROF-1
kind: correction
version: pending
date: 2026-12-28
issue: "#90"
summary: "as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine"
from: 8975762100cd
to: 01f2c17eb526
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 
-A saw profile holds the kerf and whether parts keep their grain direction. A space's profile takes the place of the shipped one with the same ID as a whole, not field by field (#75).
+A saw profile holds the kerf and whether parts keep their grain direction. A space's profile takes the place of the shipped one with the same ID as a whole, not field by field (#75). The same holds for a machine: a measured profile never keeps a value of the shipped one unseen (#90).
 
```
