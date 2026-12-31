---
id: SCR-CAM-01.CR-5
target: SCR-CAM-01
kind: correction
version: pending
date: 2026-12-30
issue: "#92"
summary: "as built (#92): one operation for each step of the history, an outline that waits for the other side, the published or typed depth of a pass, own offsets in place of Clipper2, fewer tabs where four do not fit, and the controls of the panel and the setup list"
pins: [definition@0.12.4]
from: 3e06f5ad6b08
to: d4de6068cffe
---

## Clauses

@ E1 edit
~ CAM toolbar | fixed | Job setup, Add setup, Face, Pocket, Contour, Drill, Bore, Engrave, V-carve, Relief, Simulate, Post G-code, Setup sheet, and Import copper layers in an Electronics project; tools that need a job are unavailable until one exists, with the reason on {+hover. Pocket and Contour take what is selected in the view; the tools that are not built yet say on +}hover{+ that they come in a later version+}
@ E3 edit
~ Setup list | job's setups and operations | Setup A, Setup B, each with the side that is up and its flip; operations in running order with number, name, bit and state; drag to reorder where the order is safe; right-click for [-Bit-]{+Change+} [-and speeds…,-]{+cut…,+} Move up, Move down, Turn off or Turn on, and Delete
@ E4 edit
~ Operation state mark | simulation and toolpath state | Ready (check [-mark),-]{+mark) with its time,+} Calculating (spinner), Needs a bit (amber circle), Problem (red triangle), Out of date (clock)
@ E7 edit
~ Toolpaths | operations | Blue lines for cuts and dotted lines for moves above the stock; [-only-]{+with an operation selected+} the {+others are faded and amber crosses mark where its bit does not get in; with a setup +}selected [-operation-]{+all+} [-is-]{+of its paths are+} drawn at full strength
@ E9 edit
~ Job buttons | job | {+Below the setup list +}Plan a cut,{+ and Cuts from the model while shapes that this side reaches have no cut yet, with a line that counts them;+} Change, New job and [-Delete below-]{+Delete;+} the [-setup-]{+time,+} [-list;-]{+the notes and the problem of the selected cut in one line above them;+} with more than one job, a list of the jobs above the job line
@ S7 edit
~ state no operations: a job without an operation → one line below the setup list: {+"No cuts yet. +}Plan a cut [-picks-]{+chooses+} [-its-]{+what to cut, the+} bit and [-speeds,-]{+the+} [-and-]{+speeds."; shapes that only+} the [-shapes-]{+other side reaches are named, with Add setup as the way+} to [-cut and the toolpaths come in a later version-]{+them+}
@ I1 edit
~ entry: the CAM tab (Ctrl/Cmd+4); a face selected in Model is already selected for a new [-operation-]{+operation; a new job gets the cuts of its model at once+}
@ I4 edit
~ Moving an operation that must come first (pin holes) or last (the outline) is refused with the [-reason-]{+reason,+} [-in-]{+such as "The outline is cut last, while+} the [-hint-]{+blank+} [-bar-]{+still holds the part."+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -54,3 +54,3 @@
   }
-  HBoxLayout(spacing: 4) { PushButton("Plan a cut"); PushButton("Change"); PushButton("New job"); PushButton("Delete"); Spacer(); Callout(9) }.id("E9")
+  HBoxLayout(spacing: 4) { PushButton("Plan a cut"); PushButton("Cuts from the model"); PushButton("Change"); PushButton("New job"); PushButton("Delete"); Spacer(); Callout(9) }.id("E9")
 } history: {
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 **As built (#91).** The tools of the job stand in one line below the setups (E10), so that a member can lay out the bits before starting. Whether a job was posted is not known before posting exists (#96).
+
+**As built (#92).** A new job already lists what the model asks to be cut, in a safe order; each cut waits for its bit. Pockets and contours have toolpaths, the other kinds follow with #93. The list is narrow: the whole line of a cut, with its bit and state, is on hover and in the line below when the cut is selected. The mark for "out of date" (S4) comes with the simulation (#95).
```
