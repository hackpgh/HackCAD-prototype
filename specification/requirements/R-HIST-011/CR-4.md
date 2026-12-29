---
id: R-HIST-011.CR-4
target: R-HIST-011
kind: correction
version: pending
date: 2026-12-28
issue: "#393"
summary: "As built (#393): no picture is drawn from shapes that are out of date while the new ones are being read (V1); TC-3 also starts the second rebuild while the pictures of the first are being drawn, and counts them. Was: after a second change close behind the first, some pictures were drawn twice"
from: ac76ce7e577d
to: a0eaa2a8ab8f
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -3,6 +3,6 @@
 title: Waits for rebuilds
-verifies: [C5]
+verifies: [C5, V1]
 ---
 
-GoogleTest.
+Qt Test with the off-screen renderer.
 
@@ -10,4 +10,4 @@
 
-**When** a rebuild ends and another starts 5 ms later.
+**When** a rebuild that renews 7 of the pictures ends and another that renews them again starts (a) 5 ms later, (b) as soon as the first of those pictures is drawn.
 
-**Then** no picture is begun during the second rebuild; after it, steps 8 to 14 come first.
+**Then** no picture is begun during the second rebuild; after it exactly 7 pictures are drawn, none of them from the shapes of the first rebuild; those of steps 8 to 14 come first, then the others in their order.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** After a rebuild, each step gets a small picture of the part as it was just after that step: 160 × 110 px, seen from the front, right and above. All pictures of a part use one camera, fitted to the finished part, so they can be compared like frames of a film. Faces that the step made or changed are orange. A picture is drawn again only if its step changed, so an edit renews the pictures of that step and the later ones and no others; if the finished part changes size, the camera changes and all are renewed. Drawing waits until no rebuild or preview is running and begins with the visible steps; meanwhile the old picture stays with a small spinner. A failed step has a red frame, a triangle and a cross. Steps that are not built are grey with a dashed frame. A small button at the end of the bar shows or hides the pictures; until the member chooses, they are shown in guided mode only. With pictures hidden, the bar shows names and values only. A sketch changes no face, so its picture shows the part as the step before left it, with the sketch drawn over it on its plane: its shapes in the accent colour, its regions lightly filled, and a light rectangle of its plane around them. A sketch on an origin plane before any body is the drawing alone; an empty sketch shows only its plane. While the part has no body yet, the camera fits its sketches.
+**Requirement.** After a rebuild, each step gets a small picture of the part as it was just after that step: 160 × 110 px, seen from the front, right and above. All pictures of a part use one camera, fitted to the finished part, so they can be compared like frames of a film. Faces that the step made or changed are orange. A picture is drawn again only if its step changed, so an edit renews the pictures of that step and the later ones and no others; if the finished part changes size, the camera changes and all are renewed. Drawing waits until no rebuild or preview is running and the new shapes of the steps have been read, so that no picture is made from shapes that are already out of date, and begins with the visible steps; meanwhile the old picture stays with a small spinner. A failed step has a red frame, a triangle and a cross. Steps that are not built are grey with a dashed frame. A small button at the end of the bar shows or hides the pictures; until the member chooses, they are shown in guided mode only. With pictures hidden, the bar shows names and values only. A sketch changes no face, so its picture shows the part as the step before left it, with the sketch drawn over it on its plane: its shapes in the accent colour, its regions lightly filled, and a light rectangle of its plane around them. A sketch on an origin plane before any body is the drawing alone; an empty sketch shows only its plane. While the part has no body yet, the camera fits its sketches.
 
```
