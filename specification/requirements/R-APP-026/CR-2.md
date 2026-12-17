---
id: R-APP-026.CR-2
target: R-APP-026
kind: clarification
version: 0.10.28
date: 2026-12-17
issue: "#221"
summary: "as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220"
from: 5989cac5f31d
to: 5f06b0574447
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** The interface scales from 100 to 200 % in steps of 25 % (steps assumed), in addition to the system's scaling and without a restart. At 200 % in the smallest window, 1280 × 800, everything can still be reached and no text is cut off. The themes are light, dark, high contrast and "System", and the 3D view follows them. Text has a contrast of at least 4.5:1 and outlines in the view at least 3:1. Every colour state also has a shape, line style or icon: dashes for previews, a triangle for errors, open dots for free sketch lines. If the system asks for reduced motion, the camera jumps rather than turns, and playback goes in steps. Buttons are at least 24 × 24 px.
+
+**Wide letters.** C2 is met with the letters as they are and, for the top row, with letters up to three times as wide (TC-5): the workspace tabs show their whole names while the window has room and shorten them when it has not, and the search becomes an icon. Three screens still lose text or overlap at 200 % with letters twice as wide (#219: the button of DLG-SKETCH-03.E6, the scroll arrows of SCR-PARAM-01 and two labels of SCR-SHELL-01).
 
```
