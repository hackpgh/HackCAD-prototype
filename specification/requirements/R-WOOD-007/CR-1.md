---
id: R-WOOD-007.CR-1
target: R-WOOD-007
kind: revision
version: pending
date: 2026-12-26
issue: "#76"
summary: "as built (#76): joinery"
from: eb7b0a2c53fe
to: 0fc81f9c7361
---

## Clauses

@ C3 edit
~ A-WOOD-1 MUST write a note on the part's row in the cut list: "+1 in tenon" for one end and "+1 in tenon, 2 ends" for two equal ones, and the same with "in [-dado"-]{+dado", "in rabbet"+} or "in [-rabbet".-]{+box joint".+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
+**As built (#76).** The note and the full length come from the core: the view `joints` gives them for every part that got longer, and `stock_cuts` gives the note beside the finished size. The cut list itself (R-WOOD-016) does not exist yet and will show both; until then the note is written on the part in the view. Where the panel at the side is folded away, the line "8 joints · 4 parts got longer" stands at the bottom of the view.
+
 **Verification.** GoogleTest for the notes, Qt Test for the highlight.
```
