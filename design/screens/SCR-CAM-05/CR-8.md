---
id: SCR-CAM-05.CR-8
target: SCR-CAM-05
kind: revision
version: pending
date: 2027-01-01
issue: "#101"
summary: "as built (#101): the height map is built, with the button that opens it again and what it says while points are missing"
pins: [definition@0.12.4]
from: 42c0cfb6a505
to: ce1dd81bd4c0
---

## Clauses

@ E6 replace
- Height map | machine profile | Off or On, with the points measured so far
+ Height map | machine profile | Off or On, for the side of this isolation; while it is on, the points measured so far as "‹n› of ‹n› points", that there is no G-code before all are measured or why the heights were dropped, and "Measure the copper…", which opens the height map (DLG-CAM-06) again
@ E7 edit
~ Before you cut | fixed text | That the widths are right only for a flat blank, the tip that is entered and Z zeroed on the [-copper;-]{+copper, or with the height map on only for heights measured with this bit and this zero and a blank that does not move afterwards;+} that the moves are checked against the copper read from the files and not against the member's drawing, or for a board of the project against its copper and not whether the circuit does what is wanted, so the nets are tested with a meter before power; and the dust

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -59,6 +59,11 @@
     HStack(spacing: 6) { Text("Height map").bold(); Callout(6) }
-    HStack(spacing: 12) { RadioButton("Off"); RadioButton("On", checked: true); Text("11 of 15 points") }.id("E6")
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 12) { RadioButton("Off"); RadioButton("On", checked: true) }
+      Text("11 of 15 points. No G-code for this setup until all points are measured.")
+      PushButton("Measure the copper…")
+    }
+    .frame(maxWidth: .infinity, alignment: .leading).id("E6")
     HStack(alignment: .top, spacing: 6) {
       VStack(alignment: .leading, spacing: 4) {
-        Text("The widths are right only for a blank that lies flat, a bit with the tip that is entered, and Z zeroed on the copper.")
+        Text("The widths are right only for heights that were measured with this bit and this zero, a bit with the tip that is entered, and a blank that does not move afterwards.")
         Text("HackCAD checks the moves against the copper of your board, not that the circuit does what you want. Test with a meter that no nets touch before you put power on the board.")
--- a/prose.md
+++ b/prose.md
@@ -2,4 +2,6 @@
 
-**As built (#100).** The sequence (E2) is the list of the job that every machining job has, and a click on an isolation opens E3 and E4 beside it. A board comes from files, through Import copper layers (DLG-CAM-07). The height map (E6) is not built yet. "Before you cut" (E7) stands below the values of every isolation, because a calculation cannot know whether the blank is flat or the files are right.
+**As built (#100).** The sequence (E2) is the list of the job that every machining job has, and a click on an isolation opens E3 and E4 beside it. A board comes from files, through Import copper layers (DLG-CAM-07). "Before you cut" (E7) stands below the values of every isolation, because a calculation cannot know whether the blank is flat or the files are right.
 
 **As built (#125).** Mill this board (SCR-ELEC-02) makes the same kind of job from a board of the project, and the source (E1) links the two. The paths that are shown always belong to the board as it is now. Whether they were looked at is another question, so after an edit the job counts as out of date until Update job is clicked, and until then it cannot be posted. Undo back to the board of the job makes it current again. Nets that touch (E5) are named by the design check on the board and not here.
+
+**As built (#101).** The height map (E6) belongs to the side that the isolation cuts, and a side with several isolations has one map. It is off until somebody turns it on, and the cut is then flat as before.
```
