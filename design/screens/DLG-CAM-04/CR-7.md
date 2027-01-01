---
id: DLG-CAM-04.CR-7
target: DLG-CAM-04
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): the page tells all moves and stops of the test in their order, Z between two stops, the number from the controller"
pins: [definition@0.12.4]
from: 135ce396375e
to: a517e3e6e245
---

## Clauses

@ E8 edit
~ Air-cut test | generated file | "A 50 mm square, a 50 mm circle and a [-10-]{+20+} mm Z move. The spindle stays [-off-]{+off,+} and the [-bit-]{+shapes+} [-stays-]{+are drawn+} 10 mm above zero.", where to set zero and which free room to measure there with a ruler, [-what-]{+all moves and stops of+} the [-first-]{+file+} [-slow-]{+in+} [-moves-]{+their+} [-do-]{+order+} and when to [-stop,-]{+stop it, taking the hands away before resuming,+} Save test file, then the name, with the number of the test, and the folder of the file with Open folder; "Older test files in this folder: ‹names›. Do not run them. HackCAD does not delete them." when there are some
@ E9 edit
~ What happened? | member | Once a test file is saved, also on a ready machine: Number of the test that you [-ran;-]{+ran, with "It is in the first line of the file on the controller.";+} "It went much too far, so I stopped it"; for each axis Moved the right way, or Moved the wrong way, by where the bit goes over the work, with a sentence for a machine whose table moves; the measured width and depth, and Z between [-the-]{+stop+} [-waits,-]{+2 and stop 3,+} all unnecessary when the test was stopped; The circle was round, Yes or No; Check the {+result; then what follows from it, for a shared machine that failed whether the others are warned, and, when a bad +}result{+ could not be saved, that the machine counts as not ready only until HackCAD is closed+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -123,8 +123,14 @@
     }
-    Page(step: "step 5 of 6", heading: "Air-cut test", height: 1040) {
+    Page(step: "step 5 of 6", heading: "Air-cut test", height: 1290) {
       HStack(alignment: .top, spacing: 8) {
         VStack(alignment: .leading, spacing: 8) {
-          Text("A 50 mm square, a 50 mm circle and a 10 mm Z move. The spindle stays off and the bit stays 10 mm above zero.")
+          Text("A 50 mm square, a 50 mm circle and a 20 mm Z move. The spindle stays off, and the shapes are drawn 10 mm above zero.")
           Text("Take the bit out. Jog X, Y and Z to about the middle of the machine and set the zero of all three there. Then measure the free room with a ruler, whatever is typed in as the travel: 60 mm each way along X and Y, 45 mm up and 30 mm down. With less than 30 mm each way, 30 mm up or 5 mm down, do not run it.")
-          Text("The file is in the units that you chose. First Z goes up 1 mm in about 6 seconds, and everything stands still for 5 seconds. Then X goes 1 mm to the right and Y 1 mm to the back in the same way. Keep a hand on the emergency stop, and stop at once when one of them goes on, goes much farther than 1 mm or goes the wrong way.")
+          Text("Keep a hand on the emergency stop. The machine does this:")
+          Text("1. Z goes up 1 mm in about 6 seconds, X goes right 1 mm and Y goes back 1 mm. After each it stands still for 5 seconds. Then it holds at stop 1.")
+          Text("Stop at once if one goes the wrong way, goes much farther than 1 mm, or does not stand still after the first millimeter.")
+          Text("2. Z goes up 4 mm, X goes right 4 mm and Y goes back 4 mm. It holds at stop 2. Each is now 5 mm from the zero. End the test if one is more than 6 mm. Read the height of Z.")
+          Text("3. Z goes up 20 mm. It holds at stop 3. Read the height of Z again.")
+          Text("4. It goes to the front-left corner. Z goes down 15 mm. It draws the square and the circle. Z goes up 15 mm.")
+          Text("At a stop it stands still until you press resume on the controller. Take your hands away first; the line at the stop says where it goes next. If it moves on by itself at a stop, stop it, and do not cut with files from HackCAD on this machine: it would not hold for a bit change either.")
           HStack(spacing: 8) { PushButton("Save test file"); PushButton("Open folder") }
@@ -139,3 +145,4 @@
           Text("What happened?").bold()
-          HStack(spacing: 6) { Text("Number of the test that you ran"); LineEdit("8729").frame(width: 56); Text("It is in the first line and the name of the file.").foregroundStyle(.secondary) }
+          HStack(spacing: 6) { Text("Number of the test that you ran"); LineEdit("8729").frame(width: 56) }
+          Text("It is in the first line of the file on the controller.")
           CheckBox("It went much too far, so I stopped it")
@@ -146,5 +153,5 @@
           Text("Measure the square on the machine itself, for example with a pen in place of the bit or a ruler beside the spindle. The numbers on the screen of the controller prove nothing.")
-          Text("For Z, read the height in the two waits of 20 seconds over the front left corner; the second is 10 mm lower. Stand a caliper or a ruler beside the spindle before you start, and stay clear while it moves. A caliper reads to a tenth of a millimeter, a ruler only to half of one. HackCAD takes 0.3 mm as right; with a ruler a second test may be needed.")
+          Text("For Z, read the height at stop 2 and at stop 3, while it stands still. The second is 20 mm higher. A ruler reads to about half a millimeter, so HackCAD takes 0.5 mm as right and corrects nothing smaller.")
           HStack(spacing: 6) { Text("Measured width"); LineEdit("50").frame(width: 56); Text("mm"); Text("depth"); LineEdit("50").frame(width: 56); Text("mm") }
-          HStack(spacing: 6) { Text("Z between the waits"); LineEdit("10").frame(width: 56); Text("mm") }
+          HStack(spacing: 6) { Text("Z between stop 2 and stop 3"); LineEdit("20").frame(width: 56); Text("mm") }
           HStack(spacing: 8) { Text("The circle was round"); RadioButton("Yes", checked: true); RadioButton("No") }
```
