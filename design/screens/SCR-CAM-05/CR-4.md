---
id: SCR-CAM-05.CR-4
target: SCR-CAM-05
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: What HackCAD does not read in the files of a board is named or refused, and what the member has to check before and after the cut is said (#100)
pins: [definition@0.12.4]
from: c9d9eb9fa77f
to: e0ffed95c56d
---

## Clauses

@ E7 insert after E6
+ Before you cut | fixed text | That the widths are right only for a flat blank, the tip that is entered and Z zeroed on the copper; that the moves are checked against the copper read from the files and not against the member's drawing, so the nets are tested with a meter before power; and the dust

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(tab: "CAM", type: "Electronics", units: "mm · 0.01", selected: "2 Isolation · top selected", hint: "Blue lines are isolation passes around every trace and pad") tools: {
+AppWindow(tab: "CAM", type: "Electronics", units: "mm · 0.01", selected: "2 Isolation · top selected", hint: "The bit goes around all copper. Test the nets with a meter before you put power on the board") tools: {
   CamTools(); ToolButton("Import copper layers")
@@ -63,2 +63,11 @@
     HStack(spacing: 12) { RadioButton("Off"); RadioButton("On", checked: true); Text("11 of 15 points") }.id("E6")
+    HStack(alignment: .top, spacing: 6) {
+      VStack(alignment: .leading, spacing: 4) {
+        Text("The widths are right only for a blank that lies flat, a bit with the tip that is entered, and Z zeroed on the copper.")
+        Text("HackCAD checks the moves against the copper that it read from the files, not that the files match your drawing. Compare them, and test with a meter that no nets touch before you put power on the board.")
+        Text("Milling circuit board makes fine glass dust: use dust extraction and a fitting dust mask, and do not blow or sweep it off.")
+      }
+      .font(.caption).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading).id("E7")
+      Callout(7)
+    }
     Spacer()
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**As built (#100).** The sequence (E2) is the list of the job that every machining job has, and a click on an isolation opens E3 and E4 beside it. A board comes from files, through Import copper layers (DLG-CAM-07). A board drawn in HackCAD as the source, with E1, E5, S2, S3, Mill this board and Go to the board, is not built yet, nor is the height map (E6).
+**As built (#100).** The sequence (E2) is the list of the job that every machining job has, and a click on an isolation opens E3 and E4 beside it. A board comes from files, through Import copper layers (DLG-CAM-07). A board drawn in HackCAD as the source, with E1, E5, S2, S3, Mill this board and Go to the board, is not built yet, nor is the height map (E6). "Before you cut" (E7) stands below the values of every isolation, because a calculation cannot know whether the blank is flat or the files are right.
```
