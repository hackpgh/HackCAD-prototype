---
id: R-HIST-012.CR-1
target: R-HIST-012
kind: correction
version: 0.10.38
date: 2026-12-17
issue: "#33"
summary: "as built (#33): step pictures and Split view — the pictures button at the end of the bar, the right pane is the 3D view itself (Part as rolled back), a face click closes the split, hc_fetch_shape_mesh, 128 x 88 in the bar"
from: b9f1e6aff9d9
to: 0c54494e4d24
---

## Clauses

@ C3 edit
~ A-UI-1 MUST open Split view with V for the hovered or selected step, with that step on the left and the [-finished-]{+3D+} [-part-]{+view itself+} on the right,{+ which shows the finished part or, while the history is rolled back, the part as rolled back,+} and close it with V.
@ C8 edit
~ A-UI-1 MUST{+ close Split view and+} open the step that made a face when that face is clicked in the left pane.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Hovering a step for half a second shows its picture enlarged in the lower-right corner of the viewport; the model does not move. V opens Split view: the chosen step on the left with its change in orange, the finished part on the right. Both can be turned, moved, zoomed, cut and measured. Their cameras move together until "Cameras linked" is clicked. While Split view is open, a click on another step changes the left side only and does not roll the history back. The left side cannot be edited; clicking a face there opens the step that made it through the normal editing banner. V, or "Close split (V)", returns to one view. Nothing in this requirement changes the document.
+**Requirement.** Hovering a step for half a second shows its picture enlarged in the lower-right corner of the viewport; the model does not move. V, or "Split view (V)" on the enlarged picture, opens Split view: the chosen step on the left with its change in orange, and on the right the 3D view itself, which shows the finished part, or the part as rolled back while the history is rolled back. Both can be turned, moved, zoomed, cut and measured. Their cameras move together until "Cameras linked" is clicked. While Split view is open, a click on another step changes the left side only and does not roll the history back. The left side cannot be edited; clicking a face there closes Split view and opens the step that made it through the normal editing banner. V, or "Close split (V)", returns to one view. Nothing in this requirement changes the document.
 
```
