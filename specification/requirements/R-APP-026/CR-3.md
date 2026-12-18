---
id: R-APP-026.CR-3
target: R-APP-026
kind: correction
version: 0.12.5
date: 2026-12-18
issue: "#219"
summary: "as built (#219): the three screens keep their text with letters twice as wide; the hint bar and the split label still lose some"
from: 5f06b0574447
to: 04632a1b54f7
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-**Wide letters.** C2 is met with the letters as they are and, for the top row, with letters up to three times as wide (TC-5): the workspace tabs show their whole names while the window has room and shorten them when it has not, and the search becomes an icon. Three screens still lose text or overlap at 200 % with letters twice as wide (#219: the button of DLG-SKETCH-03.E6, the scroll arrows of SCR-PARAM-01 and two labels of SCR-SHELL-01).
+**Wide letters.** C2 is met with the letters as they are and, for the top row, with letters up to three times as wide (TC-5): the workspace tabs show their whole names while the window has room and shorten them when it has not, and the search becomes an icon. With letters twice as wide the conflict card (DLG-SKETCH-03), the parameters panel (SCR-PARAM-01) and the start screen (SCR-SHELL-01) keep all their text at every scale from 100 to 200 % (#219): their sentences go on in a second line, and the tabs of the panel take a row of their own above the search instead of scrolling. With such letters the hint bar of the sketch (SCR-SKETCH-01) and the label of the left side of the split panel (SCR-MODEL-03, at 175 %) still lose text; the conflict card is checked on its own until the hint bar fits.
 
```
