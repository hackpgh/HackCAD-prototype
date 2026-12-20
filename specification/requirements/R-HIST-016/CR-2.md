---
id: R-HIST-016.CR-2
target: R-HIST-016
kind: correction
version: 0.19.10
date: 2026-12-20
issue: "#35"
summary: "as built (#35): the Result / At this step switch in the banner reads the history pictures; the old outline is the lost edges; drags leave the rebuild waiting in the core; tests use a pocket in place of Shell; on release counts only the sketch's own rebuilds"
from: 4213ef21a4ce
to: 38811000fc81
---

## Clauses

@ C5 edit
~ A-REND-1 MUST draw [-the outline of-]{+dashed+} the [-faces-]{+edges+} [-that differ from-]{+of+} the part at the opening of the sketch [-as-]{+that+} [-dashed-]{+the+} [-lines-]{+part no longer has,+} until the sketch is finished.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,6 +8,6 @@
 
-**Given** the toaster body: footprint sketch 90 × 60, Extrude 1, Fillet 2, Shell 1.
+**Given** a block: Sketch 1 of 90 × 60, Extrude 1 of 70 mm, and a pocket of 30 × 20 by 5 mm cut into its bottom by Sketch 2 and Extrude 2 (in place of Fillet and Shell, which are not built yet).
 
-**When** the sketch is opened, At this step is chosen, then the sketch is closed and opened again.
+**When** Sketch 1 is opened, At this step is chosen, then the sketch is closed and opened again; then Sketch 2 is opened with At this step; then a sketch nothing is built on is opened.
 
-**Then** at first the rounded hollow body is visible; At this step shows no body; the second opening shows Result; the rollback position never changes.
+**Then** at first the finished block is visible; At this step shows no body, while the model keeps Extrude 1; the second opening shows Result; Sketch 2 at this step shows the block without the pocket; the sketch nothing is built on has no switch; the rollback position never changes.
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,6 +8,6 @@
 
-**Given** the same sketch, with a rebuild that takes 60 ms.
+**Given** Sketch 2 of the block of TC-1 open, with a pocket that takes 60 ms to build.
 
-**When** a corner is dragged for 1 s, held still for 400 ms, dragged for 1 s and released; then 100 is typed for the width.
+**When** a corner is dragged in steps 10 ms apart, held still for 400 ms, dragged again and released; then a value is typed for its width.
 
-**Then** three rebuilds are published (pause, release, typed value); the first is requested 150 ms (± 30 ms) after the pause begins; no frame of the sketch takes more than 33 ms.
+**Then** no rebuild is requested while it moves; three rebuilds are published (pause, release, typed value); the first is requested no sooner than 150 ms after the last move; the sketch shows each move before the next one. No frame times are measured.
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,6 +8,6 @@
 
-**Given** a 90 × 60 sketch with sharp corners, Extrude 1 of 70 mm and Shell 1 of 2 mm; the sketch is open.
+**Given** the block of TC-1, with Sketch 1 open.
 
-**When** the width is typed as 120, then the depth as 3 mm so that the shell fails; the last value is undone and Finish sketch is clicked.
+**When** the width is typed as 120, then the depth as 3 mm so that the pocket no longer fits and Extrude 2 fails; At this step is chosen and Result again; Finish sketch is clicked.
 
-**Then** after the first value the old 90 mm outline is dashed; after the second the 120 mm solid is still visible and the Shell 1 chip is red; after finishing no dashed line is left.
+**Then** after the first value the old 90 mm side is dashed; after the second the 120 mm block is still visible and the Extrude 2 chip is red; At this step shows no dashed line; after finishing no dashed line is left.
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** Nothing of this requirement is built (#27 builds the background rebuild of R-HIST-002 under it). A drag now sends a command at each move, each of which stops the rebuild before it; there is no pause of 150 ms, no switch Result / At this step and no dashed outline. It comes with the Extrude tool and the history of the model (#29, #32).
+**As built.** The switch stands in the amber banner, before Back to latest, and only while the open sketch has steps built on it; each opening starts at Result. At this step shows, in place of the bodies of the part, those after the step just before the first step built on the sketch, from the pictures of the history; the rollback and the model stay as they are, and while those pictures are still being read the view keeps the finished part. A drag runs each move at once and leaves its rebuild waiting (`hc_execute_later`); the rebuild is asked for 150 ms after the last move and when the drag ends, and any other change, such as a typed value, rebuilds at once. While a rebuild waits, the views of the core that read the shapes of the bodies answer busy and the pictures of the history are not read. The old outline is made of the edges of the bodies at the opening that are no longer there, compared at a thousandth of a millimetre, cut into dashes in the colour of the edges and drawn through the part; it is hidden with At this step and the bodies switch. The view shows the bodies of the last rebuild that ended, so a running rebuild and a step that fails leave the last good solid, and the Used by chips turn red (R-HIST-014). Until Shell exists, the tests use a pocket cut by a second sketch in its place (TC-1, TC-3), and no frame times are measured (V1): TC-2 checks instead that the sketch shows each move before the next one.
```
