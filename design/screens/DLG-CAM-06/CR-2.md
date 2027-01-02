---
id: DLG-CAM-06.CR-2
target: DLG-CAM-06
kind: revision
version: pending
date: 2027-01-01
issue: "#101"
summary: "as built (#101): X and Y of each point, the unit of the readings, what to do before measuring, Clear the heights, and the states dropped, hindered and no probe file"
pins: [definition@0.12.4]
from: 680e27c13b65
to: 1f294c374069
---

## Clauses

@ E1 edit
~ Grid | board size | Columns and rows, 5 × 3 by [-default,-]{+default and from 2 × 2 to 20 × 20, over the area that the isolation cuts; the points are+} drawn [-on-]{+over+} [-the-]{+its+} [-board-]{+outline+} with [-numbers-]{+their numbers. Another grid drops what was measured+}
@ E2 replace
- Method | machine profile | "Probe" if the machine has one; otherwise "Touch off by hand"
+ Method | machine profile | "Touch off by hand"; "Probe" stands above it, and is chosen, if the machine has one and its profile knows the moves for it. Beside it is the unit the readings are in, mm or in, which starts as the unit of the machine
@ E3 replace
- Probe steps | generated file | Save probe file, run it, then Load results
+ Probe steps | generated file | "Save probe file…", run it, then "Load results…", with a reminder to test the contact by hand first and not to resume a file that stopped because a point was not touched
@ E4 edit
~ Manual steps | guide | "Move to point [-4.-]{+‹n›: X ‹x›, Y ‹y›.+} Lower the bit until it just touches the copper. Type the Z you [-read."-]{+read. Raise the bit before you move on."+} with [-Next-]{+"Next point"; X and Y are what the machine shows at the+} point
@ E5 edit
~ Map | measured values | Coloured map with the numbers shown, {+the count as "‹n› of ‹n› points", +}and the highest and {+the +}lowest {+point; a click on a +}point{+ chooses it to measure it again+}
@ E6 insert after E5
+ Before you measure | fixed text | That the bit of the isolation is used with the spindle off, that X, Y and Z zero are set on the copper first, and that zeros and board stay as they are until the isolation is cut
@ E7 insert after E6
+ Actions | map | "Clear the heights" drops all that was measured, "Turn off height map" (I2) and "Close"; closing keeps the heights in the job
@ S2 edit
~ state suspicious: a point is more than 1.5 mm from zero → "Point 7 is 2.4 mm low. Measure it [-again."-]{+again.", in the unit of the reading, and the value is not taken+}
@ S3 insert after S2
+ state dropped: the zero, the blank, the machine or the area that is cut changed → no point counts any more, and the reason stands where the guide is
@ S4 insert after S3
+ state hindered: a point lies beside the blank or too near to a clamp or a pin → it is named with the reason, and another number of columns or rows is asked for
@ S5 insert after S4
+ state no probe file: the machine has a probe, and its file cannot be made → the reason stands at the probe steps, and touching off by hand stays possible
@ I1 replace
- entry: Height map in SCR-CAM-05
+ entry: Height map in SCR-CAM-05: On opens it, and so does Measure the copper there
@ I3 insert after I2
+ Enter in the reading does the same as Next point, and the next point that is not measured is chosen

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -6,2 +6,3 @@
 VStack(alignment: .leading, spacing: 16) {
+  Text("Use the bit that will cut the isolation, with the spindle off. Set X, Y and Z zero on the copper first. Then do not change them and do not move the board until the isolation is cut.").id("E6")
   HStack(alignment: .top, spacing: 20) {
@@ -20,7 +21,7 @@
       }
-      HStack(spacing: 8) { HStack(spacing: 8) { Text("Method"); Text("Touch off by hand").bold() }.id("E2").ref("F-CAM-6.AC5"); Callout(2) }
+      HStack(spacing: 8) { HStack(spacing: 8) { Text("Method"); Text("Touch off by hand").bold(); Text("Readings in"); Text("mm").bold() }.id("E2").ref("F-CAM-6.AC5"); Callout(2) }
       HStack(alignment: .top, spacing: 8) {
         VStack(alignment: .leading, spacing: 10) {
-          Text("Move to point 12. Lower the bit until it just touches the copper. Type the Z you read.")
-          HStack(spacing: 8) { Text("Point 12"); LineEdit("0.06 mm").state(.focused).frame(width: 90); PushButton("Next point", default: true) }
+          Text("Move to point 12: X 27 mm, Y 53 mm. Lower the bit until it just touches the copper. Type the Z you read. Raise the bit before you move on.")
+          HStack(spacing: 8) { Text("Point 12"); LineEdit("0.06").state(.focused).frame(width: 90); PushButton("Next point", default: true) }
         }
@@ -33,5 +34,5 @@
         VStack(alignment: .leading, spacing: 8) {
-          HStack(spacing: 8) { Text("1"); PushButton("Save probe file") }
+          HStack(spacing: 8) { Text("1"); PushButton("Save probe file…") }
           HStack(spacing: 8) { Text("2"); Text("Run it") }
-          HStack(spacing: 8) { Text("3"); PushButton("Load results") }
+          HStack(spacing: 8) { Text("3"); PushButton("Load results…") }
         }
@@ -43,3 +44,3 @@
   }
-  HStack(spacing: 8) { PushButton("Turn off height map"); Spacer() }
+  HStack(spacing: 8) { PushButton("Clear the heights"); PushButton("Turn off height map"); Spacer(); PushButton("Close") }.id("E7")
 }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Measures the copper before a shallow cut, with or without a probe.
+
+**As built (#101).** The dialog stays open beside the window, so that the member can go between the machine and the computer. Numbers, colours and places are those of the side that is being cut: after the board is turned over, the other side has a map of its own. Heights are measured from Z zero on the copper, a raised place is above zero. No machine that HackCAD ships with is marked as having a probe, because none of them was tried with one, so the method is Touch off by hand there and the probe steps do not appear.
```
