---
id: R-ELEC-046.CR-2
target: R-ELEC-046
kind: correction
version: pending
date: 2027-01-02
issue: 133
summary: "As built (#133): only the parts after the 500th stand in rows"
from: 002b023b794d
to: 5a55a047bfbe
---

## Clauses

@ C8 edit
~ A-ELEC-1 MUST put the parts {+after the 500th +}of a circuit[- of more than 500-] in rows, with net labels in place of lines, and refuse to move [-them-]{+any symbol of such a circuit+} with a sentence that says why.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-A circuit of more than 500 parts is too large for a drawing that can be read at a glance. Its parts stand in rows, with net labels only, and cannot be moved. Tidy layout works beside the window and can be stopped.
+A circuit of more than 500 parts is too large for a drawing that can be read at a glance. The parts after the 500th stand in rows, with net labels only, and no symbol of it can be moved. Tidy layout works beside the window and can be stopped.
 
```
