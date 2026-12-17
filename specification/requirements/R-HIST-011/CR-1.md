---
id: R-HIST-011.CR-1
target: R-HIST-011
kind: correction
version: 0.10.38
date: 2026-12-17
issue: "#33"
summary: "as built (#33): step pictures and Split view — the pictures button at the end of the bar, the right pane is the 3D view itself (Part as rolled back), a face click closes the split, hc_fetch_shape_mesh, 128 x 88 in the bar"
from: 00c672f70612
to: db3e63119a47
---

## Clauses

@ C8 replace
- A-UI-1 MUST follow the toolbar's setting for pictures and, when they are hidden, show name and value only.
+ A-UI-1 MUST show or hide the pictures by the "Show pictures" / "Hide pictures" button at the end of the bar, which is a setting of the member that follows guided mode until it is chosen, and, when they are hidden, show name and value only.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** After a rebuild, each step gets a small picture of the part as it was just after that step: 160 × 110 px, seen from the front, right and above. All pictures of a part use one camera, fitted to the finished part, so they can be compared like frames of a film. Faces that the step made or changed are orange. A picture is drawn again only if its step changed, so an edit renews the pictures of that step and the later ones and no others; if the finished part changes size, the camera changes and all are renewed. Drawing waits until no rebuild or preview is running and begins with the visible steps; meanwhile the old picture stays with a small spinner. A failed step has a red frame, a triangle and a cross. Steps that are not built are grey with a dashed frame. If pictures are hidden on the toolbar, the bar shows names and values only.
+**Requirement.** After a rebuild, each step gets a small picture of the part as it was just after that step: 160 × 110 px, seen from the front, right and above. All pictures of a part use one camera, fitted to the finished part, so they can be compared like frames of a film. Faces that the step made or changed are orange. A picture is drawn again only if its step changed, so an edit renews the pictures of that step and the later ones and no others; if the finished part changes size, the camera changes and all are renewed. Drawing waits until no rebuild or preview is running and begins with the visible steps; meanwhile the old picture stays with a small spinner. A failed step has a red frame, a triangle and a cross. Steps that are not built are grey with a dashed frame. A small button at the end of the bar shows or hides the pictures; until the member chooses, they are shown in guided mode only. With pictures hidden, the bar shows names and values only. A sketch changes no face, so its picture is that of the step before it, and both share one drawing.
 
```
