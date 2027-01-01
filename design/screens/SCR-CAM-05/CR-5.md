---
id: SCR-CAM-05.CR-5
target: SCR-CAM-05
kind: correction
version: pending
date: 2026-12-31
issue: 125
summary: The source of a board of the project with its link, Update job, Go to the board and Choose another board; the last check in its words (#125)
pins: [definition@0.12.4]
from: e0ffed95c56d
to: 21507c696dd4
---

## Clauses

@ E1 edit
~ Source | board | For a board of the project [-its-]{+"From+} [-name-]{+the board ‹name› · linked"+} with [-a-]{+Go+} [-link-]{+to+} [-mark;-]{+the board, and Update job when the board changed;+} a board from files is a part of the project, whose files Import copper layers (DLG-CAM-07) [-read-]{+read, and has no such line. It stands above the sequence and above the values of an isolation+}
@ E4 edit
~ Narrow gaps | board and bit | "‹n› gaps are narrower than the bit's ‹width› cut", marked on the board and listed with their widths; a button names the finer bit or the smaller depth that fits, if there is one; [-for a board of the project also -]Go to the board{+ is at the source (E1), and the board view marks the same gaps+}
@ E5 edit
~ Touching nets | board | "SDA touches 5V", with Go to the {+board. Not built here: the design check on the +}board{+ names nets that touch, and no job is made or updated before they are apart+}
@ E7 edit
~ Before you cut | fixed text | That the widths are right only for a flat blank, the tip that is entered and Z zeroed on the copper; that the moves are checked against the copper read from the files and not against the member's drawing, {+or for a board of the project against its copper and not whether the circuit does what is wanted, +}so the nets are tested with a meter before power; and the dust
@ S2 replace
- state linked: the board changed → operations refresh, and the simulation is marked out of date
+ state linked: the board changed → the paths shown follow the board, the simulation is marked out of date, and the job cannot be posted until Update job is clicked: "The milling job is older than the board. Update the job first."
@ S3 edit
~ state link broken: the board was deleted →{+ "The board of this job was deleted. Choose another board.";+} the operations stay for viewing and cannot be posted, [-with-]{+and+} Choose another board{+ lists the other milled boards, if there are any+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -29,9 +29,7 @@
     HStack(spacing: 6) { Text("Source").bold(); Callout(1) }
-    HStack(spacing: 8) {
-      Image(systemName: "link")
-      Text("Main board").bold()
-      Text("linked").foregroundStyle(.secondary)
-      Spacer()
+    VStack(alignment: .leading, spacing: 6) {
+      Text("From the board Main board · linked")
+      PushButton("Go to the board")
     }
-    .padding(8).frame(maxWidth: .infinity).background(.surface).border(.separator).cornerRadius(3).id("E1").ref("F-CAM-8.AC1")
+    .frame(maxWidth: .infinity, alignment: .leading).id("E1").ref("F-CAM-8.AC1")
     HStack(spacing: 6) { Text("Isolation").bold(); Callout(3) }
@@ -52,3 +50,3 @@
       VStack(alignment: .leading, spacing: 2) { Text("Gap 1 · 0.12 mm wide, the bit cuts 0.15 mm"); Text("Gap 2 · 0.14 mm wide, the bit cuts 0.15 mm") }
-      HStack(spacing: 6) { PushButton("Use 10° engraver: it cuts 0.12 mm wide"); PushButton("Go to the board") }
+      PushButton("Use 10° engraver: it cuts 0.12 mm wide")
     }
@@ -66,3 +64,3 @@
         Text("The widths are right only for a blank that lies flat, a bit with the tip that is entered, and Z zeroed on the copper.")
-        Text("HackCAD checks the moves against the copper that it read from the files, not that the files match your drawing. Compare them, and test with a meter that no nets touch before you put power on the board.")
+        Text("HackCAD checks the moves against the copper of your board, not that the circuit does what you want. Test with a meter that no nets touch before you put power on the board.")
         Text("Milling circuit board makes fine glass dust: use dust extraction and a fitting dust mask, and do not blow or sweep it off.")
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,4 @@
 
-**As built (#100).** The sequence (E2) is the list of the job that every machining job has, and a click on an isolation opens E3 and E4 beside it. A board comes from files, through Import copper layers (DLG-CAM-07). A board drawn in HackCAD as the source, with E1, E5, S2, S3, Mill this board and Go to the board, is not built yet, nor is the height map (E6). "Before you cut" (E7) stands below the values of every isolation, because a calculation cannot know whether the blank is flat or the files are right.
+**As built (#100).** The sequence (E2) is the list of the job that every machining job has, and a click on an isolation opens E3 and E4 beside it. A board comes from files, through Import copper layers (DLG-CAM-07). The height map (E6) is not built yet. "Before you cut" (E7) stands below the values of every isolation, because a calculation cannot know whether the blank is flat or the files are right.
+
+**As built (#125).** Mill this board (SCR-ELEC-02) makes the same kind of job from a board of the project, and the source (E1) links the two. The paths that are shown always belong to the board as it is now. Whether they were looked at is another question, so after an edit the job counts as out of date until Update job is clicked, and until then it cannot be posted. Undo back to the board of the job makes it current again. Nets that touch (E5) are named by the design check on the board and not here.
```
