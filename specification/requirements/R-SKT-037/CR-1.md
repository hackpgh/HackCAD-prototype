---
id: R-SKT-037.CR-1
target: R-SKT-037
kind: correction
version: 0.10.37
date: 2026-12-17
issue: "#37"
summary: "as built (#37): TC-1 uses parts made in the project with named cuts (no library parts yet, C1 not verified); C8 for what is not listed, verified by TC-2"
from: 86438a305f59
to: c087adea823d
---

## Clauses

@ C8 insert after C7
+ A-DOC-1 MUST NOT list a feature that is switched off, stands after the rollback bar, or is built from the sketch being drawn.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -3,3 +3,3 @@
 title: Rail, beam and nut
-verifies: [C1, C3, C5]
+verifies: [C3, C5]
 ---
@@ -8,3 +8,3 @@
 
-**Given** a sketch on the outer face of a 40 × 80 C-beam rail, an X beam and a lead screw nut, each with named features.
+**Given** a sketch on the Top plane above a rail, an X beam and a lead screw nut made in the project, each with named cuts: the rail's "Outer V-slot, left" and "Outer V-slot, right", the beam's "End holes" (4) and the nut's "Mounting holes" (4).
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: A part made here
-verifies: [C2]
+verifies: [C2, C8]
 ---
@@ -12,2 +12,2 @@
 
-**Then** the list is "Hole 1 (4)", "Slot 1", "Grip edge".
+**Then** the list is "Hole 1 (4)", "Slot 1", "Grip edge"; with the rollback bar after Hole 1 it is "Hole 1 (4)" alone, and with Slot 1 switched off it is "Hole 1 (4)", "Grip edge".
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Hovering a name lights up the feature on the part, even behind other parts. Ticking it copies its edges into the sketch, linked as with Project; unticking takes them out again. A search field appears for more than 10 features (an assumed limit). A part without named features says so and suggests clicking its edges.
+Hovering a name lights up the feature on the part, even behind other parts. Ticking it copies its edges into the sketch, linked as with Project; unticking takes them out again. A search field appears for more than 10 features (an assumed limit). A part without named features says so and suggests clicking its edges. A feature that is switched off, stands after the rollback bar, or is built from the sketch itself is not listed.
 
```
