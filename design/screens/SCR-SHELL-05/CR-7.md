---
id: SCR-SHELL-05.CR-7
target: SCR-SHELL-05
kind: revision
version: 0.10.6
date: 2026-12-18
issue: "#30"
summary: "as built (#30): Revolve turns about a line of its sketch or one of the sketch's axes, not an edge; Sweep follows curves of one sketch, not edges, and Follow face starts on a flat face; a loft's matches cannot be moved; the Revolve, Sweep and Loft panels as built (no angle arrow, Follow face or guide curves in the panel, Operation as a list, hints and the loft order line); pictures of the three tools"
pins: [definition@0.5.0]
from: 68d6a8f10a9e
to: 4ae81c9236a2
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -9 +9,3 @@
 **Readable tool names (SRC-34).** The tool names were too small and too pale: macOS gives tool buttons a font of 10 pt, not the standard 13 pt of other controls, and most names showed in the pale grey of disabled buttons when nothing was selected, which is hard to read on a laptop. A4 holds them to the sizes and the contrast of UXR-SHELL-004.
+
+**Pictures of the tools.** Each tool has its picture in this folder, drawn on the 56 x 40 sheet that the app draws them from (`tool-extrude.svg` and so on). Revolve (a turned leg with an arrow round its axis), Sweep (a bent pipe along its path) and Loft (a circle blended into a square) were added as built (#30).
--- /dev/null
+++ b/tool-loft.svg
@@ -0,0 +1,7 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<path d="M12 30 26 36 40 30 33 10H19z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" stroke-linecap="round"/>
+<path d="M26 36 40 30 33 10H26z" fill="#7fb0e4" stroke="#7fb0e4" stroke-width="1.3" stroke-linejoin="round" stroke-linecap="round"/>
+<path d="M12 30 26 36 40 30 33 10H19z" fill="none" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" stroke-linecap="round"/>
+<circle cx="26" cy="10" r="7" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" stroke-linecap="round"/>
+<path d="M12 30 19 10M40 30 33 10M12 30 26 36 40 30" fill="none" stroke="#e8590c" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round"/>
+</svg>
--- /dev/null
+++ b/tool-revolve.svg
@@ -0,0 +1,7 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<path d="M20 6H36C36 12 32 14 32 18C32 23 38 26 38 31H18C18 26 24 23 24 18C24 14 20 12 20 6z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" stroke-linecap="round"/>
+<path d="M28 6H36C36 12 32 14 32 18C32 23 38 26 38 31H28z" fill="#7fb0e4" stroke="#7fb0e4" stroke-width="1.3" stroke-linejoin="round" stroke-linecap="round"/>
+<path d="M20 6H36C36 12 32 14 32 18C32 23 38 26 38 31H18C18 26 24 23 24 18C24 14 20 12 20 6z" fill="none" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" stroke-linecap="round"/>
+<path d="M28 2V35" fill="none" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" stroke-linecap="round"/>
+<path d="M12 30C12 38 44 38 44 30M41 29l3 1 1-3" fill="none" stroke="#e8590c" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round"/>
+</svg>
--- /dev/null
+++ b/tool-sweep.svg
@@ -0,0 +1,6 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 56 40" width="56" height="40" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="56" height="40" fill="#f1f3f5"/>
+<path d="M6 31C6 14 20 8 38 8V18C24 18 15 21 15 31z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" stroke-linecap="round"/>
+<path d="M6 31C6 34 15 34 15 31C15 28 6 28 6 31z" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" stroke-linecap="round"/>
+<circle cx="38" cy="13" r="5" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" stroke-linecap="round"/>
+<path d="M10.5 37V31C10.5 18 22 13 38 13H50M47 10l3 3-3 3" fill="none" stroke="#e8590c" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round"/>
+</svg>
```
