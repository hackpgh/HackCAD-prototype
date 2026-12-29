---
id: SCR-CAM-01.CR-4
target: SCR-CAM-01
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are"
pins: [definition@0.12.3]
from: af612f426513
to: 3e06f5ad6b08
---

## Clauses

@ E3 edit
~ Setup list | job's setups and operations | Setup A, Setup B, each with the side that is up and its flip; operations in running order with number, name, bit and state; drag to reorder where the order is safe; right-click for {+Bit and speeds…, +}Move up, Move down, Turn off or Turn on, and Delete
@ E9 edit
~ Job buttons | job |{+ Plan a cut,+} Change, New job and Delete below the setup list; with more than one job, a list of the jobs above the job line
@ E10 insert after E9
+ Tools of the job | job | Below the setup list, each bit that the cuts use with its number, such as T1 1/4 in flat upcut; with a gap in the numbers the line which are skipped and Renumber tools; when the job was posted before that, the line that the posted files no longer match and have to be posted again
@ S7 edit
~ state no operations: a job without an operation → one line below the setup [-list-]{+list:+} [-that-]{+Plan+} [-says-]{+a+} [-how-]{+cut+} [-operations-]{+picks+} [-are-]{+its+} [-added-]{+bit and speeds, and the shapes to cut and the toolpaths come in a later version+}
@ I2 edit
~ [-Clicking-]{+A double-click on+} an [-operation-]{+operation, Enter, its menu, or Plan a cut+} opens SCR-CAM-02; Job setup opens DLG-CAM-01; Add setup opens DLG-CAM-02

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -37,3 +37,3 @@
     OpRow(name: "4 Drill · screw holes", bit: "T3 · 1/8 in flat")
-    VStack(spacing: 0) { OpRow(name: "5 Countersink · screws", bit: "T4 · 82° countersink", state: "Needs a bit") }.id("E4")
+    VStack(spacing: 0) { OpRow(name: "5 Countersink · screws", bit: "T5 · 82° countersink", state: "Needs a bit") }.id("E4")
     OpRow(name: "6 Engrave · fence scale", bit: "T2 · 60° V-bit", state: "Calculating")
@@ -45,3 +45,12 @@
   .frame(maxWidth: .infinity, maxHeight: .infinity).background(.surface).border(.separator).id("E3").ref("F-CAM-1.AC4")
-  HBoxLayout(spacing: 4) { PushButton("Change"); PushButton("New job"); PushButton("Delete"); Spacer(); Callout(9) }.id("E9")
+  HBoxLayout(spacing: 6) {
+    VStack(alignment: .leading, spacing: 4) {
+      Text("T1 1/4 in flat upcut · T2 60° V-bit · T3 1/8 in flat · T5 82° countersink").font(.caption)
+      Text("Tool numbers skip from T3 to T5").font(.caption).foregroundStyle(.orange)
+      PushButton("Renumber tools")
+    }
+    .id("E10")
+    Spacer(); Callout(10)
+  }
+  HBoxLayout(spacing: 4) { PushButton("Plan a cut"); PushButton("Change"); PushButton("New job"); PushButton("Delete"); Spacer(); Callout(9) }.id("E9")
 } history: {
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The place where a job is built. The setup list stands in the properties panel, so that the model and its parts stay in reach on the left. It is the story of the job from first cut to last. Clicking the blank picks nothing: the part inside it can be selected as in the Model tab.
+
+**As built (#91).** The tools of the job stand in one line below the setups (E10), so that a member can lay out the bits before starting. Whether a job was posted is not known before posting exists (#96).
```
