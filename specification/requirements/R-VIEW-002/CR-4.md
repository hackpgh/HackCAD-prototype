---
id: R-VIEW-002.CR-4
target: R-VIEW-002
kind: correction
version: 0.8.7
date: 2026-12-15
issue: "#153"
summary: "as built (#153): just beside the model, an edge or corner in reach of a pick is what a pan or orbit takes hold of"
from: 8c8f6939b99e
to: 7dc239ee4127
---

## Clauses

@ C4 edit
~ A-REND-1 MUST orbit around the point under the pointer,{+ where beside the model an edge or corner within the 6 px reach of R-VIEW-003 counts with its depth,+} or the centre of the model when nothing is there, and keep the model's up direction vertical.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,2 +10,2 @@
 **When** the middle button is dragged, Shift and the middle button are dragged, and the wheel is turned; then again in Fusion style; then, in each style, two-finger scroll events (with a scroll phase and a pixel delta) are sent with no modifier, with Option (Alt), and with Control, and a pinch is sent.
-**Then** in the default style the first turns the view with the corner fixed on screen within 1 px and vertical edges still vertical in front view, the second shifts it, and the third keeps the corner under the pointer within 1 px; in Fusion style the first two are swapped; in both styles the plain two-finger drag and the pinch zoom with the corner under the pointer within 1 px, the Option (Alt) drag orbits with vertical edges still vertical, and the Control drag pans without turning or zooming.
+**Then** in the default style the first turns the view with the corner fixed on screen within 1 px, also when the press is just outside the corner or an edge, and vertical edges still vertical in front view, the second shifts it, and the third keeps the corner under the pointer within 1 px; in Fusion style the first two are swapped; in both styles the plain two-finger drag and the pinch zoom with the corner under the pointer within 1 px, the Option (Alt) drag orbits with vertical edges still vertical, and the Control drag pans without turning or zooming.
```
