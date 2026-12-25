---
id: R-DRW-009.CR-2
target: R-DRW-009
kind: revision
version: pending
date: 2026-12-25
issue: 344
summary: callouts of slotted holes (#344, SRC-45)
from: 9fbadcdf5452
to: 2e24893882b9
---

## Clauses

@ meta.source
- [F-DRW-3.C3, F-DRW-3.AC2, F-DRW-3.AC3]
+ [SRC-45, F-DRW-3.C3, F-DRW-3.AC2, F-DRW-3.AC3]
@ C6 insert after C5
+ A-DRW-1 MUST write the callout of a slotted hole as its width, its whole length and SLOT, then its depth or THRU, joined with a count when equal, and place it when model dimensions are imported.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: Slotted holes
+verifies: [C6]
+---
+
+Framework: GoogleTest.
+
+**Given** a plate with two equal through slots 5 mm wide and 20 mm long over all, and one slot 6 × 30 mm that is 4 mm deep.
+
+**When** the model dimensions are imported, and the width of the pair is then changed to 6 mm.
+
+**Then** the callouts read `2X 5 × 20 SLOT THRU` and `6 × 30 SLOT ↧4`, nothing about slots is in the list of what was not placed, and the first callout follows the change; the hole table names the same sizes.
--- a/prose.md
+++ b/prose.md
@@ -9,2 +9,3 @@
 | ⌀0.190 in with an 82° countersink for a #10 flat head | `⌀0.190 THRU` then `⌵⌀0.385 × 82°` |
+| Two slots 5 wide and 20 long over all, through | `2X 5 × 20 SLOT THRU` |
 
```
