---
id: R-WOOD-010.CR-1
target: R-WOOD-010
kind: revision
version: pending
date: 2026-12-27
issue: "#77"
summary: "as built (#77): cabinet, drawers and panel from boards"
from: cf0cbbf1f103
to: 4efebf686768
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,3 +8,3 @@
 
-**Given** the panel dialog with 22 in and 5 1/2 in,
+**Given** the tool Panel from boards with 22 in and 5 1/2 in,
 **when** the width becomes 5,
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
+**As built (#77).** The board width is the widest a board may get. A joint is moved with the pointer; the widths cannot be typed one by one. There is no cut list yet (#81), so C4 is met only in part: the view `glue_ups` gives every board of every panel with its width, length, thickness and rings, and the cut list must take these in place of the one body. The rule about alternating rings is common shop advice and is not a matter of strength.
+
 **Verification.** GoogleTest; Qt Test for the picture.
```
