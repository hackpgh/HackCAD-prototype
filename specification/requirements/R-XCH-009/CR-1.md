---
id: R-XCH-009.CR-1
target: R-XCH-009
kind: correction
version: pending
date: 2026-12-25
issue: "#70"
summary: "as built (#70): the PDF options, the ways to them, and Qt's PDF writer"
from: efe1de47823c
to: a32372b49efd
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** a sheet with the note "Ø22 H7", two equal radii of 6 driven by the parameter `r_corner`, and a hidden edge, with the member's style set to Guided; at 1:1 and 1:4.
+**Given** a sheet with the text "Ø22 H7" in its title block, two equal radii of 6 driven by the parameter `r_corner`, and a hidden edge, with the member's style set to Guided; at 1:1 and 1:4.
 **When** it is exported and parsed.
```
