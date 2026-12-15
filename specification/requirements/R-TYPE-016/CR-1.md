---
id: R-TYPE-016.CR-1
target: R-TYPE-016
kind: correction
version: 0.8.3
date: 2026-12-15
issue: "#155"
summary: "as built (#155): the cause was also a 10 pt font that macOS gives to tool buttons; how the test measures"
from: dd2280898315
to: 9968ff6decad
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,4 +2,4 @@
 
-**Cause found (SRC-34).** The tool names were already the 13 pt system font, the same as the tool-set segments, at device pixel ratio 2: there was no scaling fault. With nothing selected most tools cannot be used, and Qt drew their names in the disabled grey #a0a0a0 on the #efefef toolbar, a contrast of about 2.3:1, on flat buttons without a frame, which reads as small, faint text on a laptop. The interface scale that would let a member enlarge everything (R-APP-026.C1) is not built yet. The secondary grey is #6b6b6b in the light theme and #9c9c9c in the dark one, both above 4.5:1. The toolbar's fixed 34 px height would cut off larger text.
+**Cause found (SRC-34).** There were two causes, and neither is a fault in scaling. First, Qt gives tool buttons a font of their own on macOS, the small system font of 10 pt, while the tool-set segments beside them use 13 pt (Qt 6.12.1, measured while building). The toolbar therefore sets the size of the app's font on its tools. Second, with nothing selected most tools cannot be used, and Qt drew their names in the disabled grey #a0a0a0 on the #efefef toolbar, a contrast of about 2.3:1, on flat buttons without a frame. The secondary grey is #6b6b6b in the light theme and #9c9c9c in the dark one, both above 4.5:1 (4.6:1 and 4.7:1). The toolbar's fixed height of 34 px would have cut off larger text; it is still 34 px at the usual font. The interface scale that lets a member enlarge everything is R-APP-026.
 
-**Verification.** Qt Test reading fonts and palette colours at device pixel ratio 1 and 2.
+**Verification.** Qt Test at device pixel ratio 1 and 2, reading the fonts, and the colours from pictures of the toolbar in both themes. One test gives tool buttons a smaller font on purpose, as macOS does.
```
