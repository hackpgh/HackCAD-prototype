---
id: R-FEAT-026.CR-1
target: R-FEAT-026
kind: correction
version: 0.19.15
date: 2026-12-20
issue: "#47"
summary: "as built (#47): Edge profile picks a sketch from a drop-down and tangent chains of edges; fits grow a cut and shrink a join; Turn row; red in the panel; edges of another body read at the step; no thumbnails or Sketch a new one"
from: 32f5f722c76d
to: ea9092ce0b8e
---

## Clauses

@ C2 edit
~ A-EVAL-1 MUST place the profile's origin on the edge, with [-its-]{+the sketch's own+} X axis [-in-]{+into+} the face the edge bounds and its Y axis along the other face, {+whatever plane the sketch lies on, +}and turn it over with Upside down and Other side.
@ C4 edit
~ A-EVAL-1 MUST offset the whole profile by the gap of the chosen [-fit-]{+fit, outwards for a cut+} and{+ inwards for a join or a new body, and move it along its X axis+} by the inset.
@ C7 insert after C6
+ A-EVAL-1 MUST read the picked edges of another body as that body is at the step, so that later steps on it do not move the profile.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: Matching foot
-verifies: [C4, C5]
+verifies: [C4, C5, C7]
 ---
@@ -8,5 +8,5 @@
 
-**Given** the cell, and the foot made from the same sketch with Clearance (0.25 mm).
+**Given** a 42 × 42 × 5 mm block with 4 mm corners; from the same stepped sketch round its top loop, the foot as New body with Clearance (0.25 mm), then the cell as Cut.
 
-**When** the foot is placed in the cell; then the upright part becomes 2.3 mm.
+**When** the foot is measured against the cell where it stands; then the upright part of the sketch becomes 2.3 mm.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,3 +8,3 @@
 
-**Given** a bin's top loop; a box with sharp corners; an open profile; a profile 5 mm wide at an inner corner of 2 mm radius.
+**Given** a 42 × 42 × 5 mm bin with 4 mm corners and its top loop; a 30 × 20 × 10 mm box with sharp corners and a 2 mm square profile round its four top edges; an open profile; a profile 5 mm wide towards the axis of a corner of 2 mm radius (the inner side of the bend).
 
@@ -12,2 +12,2 @@
 
-**Then** the lip is one body with the bin; the box has four mitred corners; the last two give open_profile and corner_too_tight with the corner's name.
+**Then** the lip is one body with the bin; the box has four mitred corners, the ring cut off 2 mm square all round; the last two give open_profile and corner_too_tight with the corner's name.
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** Sections through the sides and corners.
+
+**As built (#47).** The step is `add_edge_profile` (IDs `edge_profile-1`, `edge_profile-2`, …) with the sketch, the picked edges, the operation, the fit, Upside down, Other side and the inset. The fit's gap comes from the named fits (R-FEAT-023): a cut grows by it, a lip or a foot shrinks by it. When the edges belong to another body that later steps change, as the cell cut after its foot, they are read as that body was at this step (C7). A corner that is too tight names the edge, as in "Profile too wide for this corner: Edge between Top face and Side 11".
```
