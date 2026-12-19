---
id: R-HIST-011.CR-3
target: R-HIST-011
kind: revision
version: 0.16.0
date: 2026-12-18
issue: "#253"
summary: "A sketch step's picture shows its drawing on its plane over the shape of the step before it (C9, TC-5); while the part has no body the camera fits its sketches (C2). Was: a sketch took the picture of the step before it, an empty grey box for a first sketch (developer's bug report, #253)"
from: 2dea66826a9d
to: ac76ce7e577d
---

## Clauses

@ C2 edit
~ A-REND-1 MUST fit the camera to the bounding box of the finished [-part-]{+part, or of the part's sketches while it has no body,+} and use that camera for every step of the part.
@ C9 insert after C8
+ A-REND-1 MUST draw a sketch step as the shape of the step before it (none for a first step) with the sketch over it as a selected sketch shows in the model: its plane as a light rectangle around its shapes, its regions lightly filled and its shapes in the accent colour; a sketch without shapes shows its plane alone, as large as the origin planes. Its picture is keyed also by the drawing of the sketch.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: A sketch step shows its drawing
+verifies: [C2, C9]
+---
+
+Qt Test with the off-screen renderer.
+
+**Given** a part whose first step is a sketch on the Top plane (a 40 × 20 mm rectangle and a circle) and whose second is an empty sketch on the Front plane.
+
+**When** the pictures are drawn; then a 40 × 20 × 10 mm block and a sketch with a circle on its side are added.
+
+**Then** the first sketch's picture has its shapes in the accent colour; the empty sketch's picture shows its plane and no accent colour; the sketch on the side shows more accent colour than the block's picture; the hover card draws a sketch step too.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** After a rebuild, each step gets a small picture of the part as it was just after that step: 160 × 110 px, seen from the front, right and above. All pictures of a part use one camera, fitted to the finished part, so they can be compared like frames of a film. Faces that the step made or changed are orange. A picture is drawn again only if its step changed, so an edit renews the pictures of that step and the later ones and no others; if the finished part changes size, the camera changes and all are renewed. Drawing waits until no rebuild or preview is running and begins with the visible steps; meanwhile the old picture stays with a small spinner. A failed step has a red frame, a triangle and a cross. Steps that are not built are grey with a dashed frame. A small button at the end of the bar shows or hides the pictures; until the member chooses, they are shown in guided mode only. With pictures hidden, the bar shows names and values only. A sketch changes no face, so its picture is that of the step before it, and both share one drawing.
+**Requirement.** After a rebuild, each step gets a small picture of the part as it was just after that step: 160 × 110 px, seen from the front, right and above. All pictures of a part use one camera, fitted to the finished part, so they can be compared like frames of a film. Faces that the step made or changed are orange. A picture is drawn again only if its step changed, so an edit renews the pictures of that step and the later ones and no others; if the finished part changes size, the camera changes and all are renewed. Drawing waits until no rebuild or preview is running and begins with the visible steps; meanwhile the old picture stays with a small spinner. A failed step has a red frame, a triangle and a cross. Steps that are not built are grey with a dashed frame. A small button at the end of the bar shows or hides the pictures; until the member chooses, they are shown in guided mode only. With pictures hidden, the bar shows names and values only. A sketch changes no face, so its picture shows the part as the step before left it, with the sketch drawn over it on its plane: its shapes in the accent colour, its regions lightly filled, and a light rectangle of its plane around them. A sketch on an origin plane before any body is the drawing alone; an empty sketch shows only its plane. While the part has no body yet, the camera fits its sketches.
 
```
