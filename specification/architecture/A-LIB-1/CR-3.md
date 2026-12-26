---
id: A-LIB-1.CR-3
target: A-LIB-1
kind: clarification
version: pending
date: 2026-12-25
issue: "#357"
summary: "as built (#357): one reader for a part that is saved, sent or published, and one way in FloatingCard for a card to stay off the corner of the view; no behaviour change"
from: 0390639b185b
to: dd036f9046d1
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 The same component reads and writes the space folder and turns a part into a shape for a sketch, so the window holds no rule about either.
+
+A text that is about to be saved, sent or published is read in one place, `space_files::sendable_part()` (`space_files.h`, #357): it reads the part and then refuses what may not be put in a library, so that what may be sent is stated once.
```
