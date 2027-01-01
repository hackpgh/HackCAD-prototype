---
id: DLG-CAM-04.CR-4
target: DLG-CAM-04
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): what the test does first and when to stop, the number of the test, directions by the bit over the work, the measured Z, and what a copy takes along"
pins: [definition@0.12.4]
from: fff7f5968868
to: 0ffc09ace0e7
---

## Clauses

@ E8 edit
~ Air-cut test | generated file | "A 50 mm square, a 50 mm circle and a 10 mm Z move. The spindle stays off and the bit stays 10 mm above zero.", where to set zero [-first,-]{+and which free room to measure there with a ruler, what the first slow moves do and when to stop,+} Save test file, then the [-name-]{+name, with the number of the test,+} and{+ the+} folder of the file with Open [-folder-]{+folder; "Older test files in this folder" names those of earlier tests+}
@ E9 edit
~ What happened? | member | Once [-the-]{+a+} test file is [-saved:-]{+saved, also on a ready machine: Number of the test that you ran; "It went much too far, so I stopped it";+} for each axis Moved the right way, or Moved the wrong [-way;-]{+way, by where the bit goes over the work, with a sentence for a machine whose table moves;+} the measured width and depth, [-which-]{+and+} [-a-]{+Z+} [-wrong-]{+between+} [-way-]{+the+} [-makes-]{+waits,+} [-unnecessary;-]{+all unnecessary when the test was stopped;+} The circle was round, Yes or No; Check the result
@ E11 edit
~ Save to space library | - | Shares a ready profile with every member; Replace version N when [-somebody-]{+the+} [-saved-]{+space+} [-a-]{+has+} [-newer-]{+another version than the+} one [-meanwhile,-]{+that this machine is made from,+} after showing who and what
@ S3 edit
~ state units: the measured size is off by more than 5% → "The square is 1.97 mm instead of 50 mm. The units are probably [-wrong."-]{+wrong.", with the steps per millimeter in the controller as the usual cause; also when the test was stopped because the machine went much too far+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -126,5 +126,7 @@
           Text("A 50 mm square, a 50 mm circle and a 10 mm Z move. The spindle stays off and the bit stays 10 mm above zero.")
-          Text("Take the bit out. Jog to the middle of the machine, with Z about halfway up, and set the zero of X, Y and Z there. Run the file with a hand on the emergency stop, and stop at once when an axis goes the wrong way.")
+          Text("Take the bit out. Jog X, Y and Z to about the middle of the machine and set the zero of all three there. Then measure the free room with a ruler, whatever is typed in as the travel: 60 mm each way along X and Y, 45 mm up and 30 mm down. With less than 30 mm each way, 30 mm up or 5 mm down, do not run it.")
+          Text("The file is in the units that you chose. First Z goes up 1 mm in about 6 seconds, and everything stands still for 5 seconds. Then X goes 1 mm to the right and Y 1 mm to the back in the same way. Keep a hand on the emergency stop, and stop at once when one of them goes on, goes much farther than 1 mm or goes the wrong way.")
           HStack(spacing: 8) { PushButton("Save test file"); PushButton("Open folder") }
-          Text("Saved as shapeoko-back-bench-AIRCUT.nc in the folder G-code")
+          Text("Saved as shapeoko-back-bench-AIRCUT-2.nc in G-code")
+          Text("Older test files in this folder: shapeoko-back-bench-AIRCUT-1.nc. Do not run them. HackCAD does not delete them.")
         }
@@ -136,8 +138,12 @@
           Text("What happened?").bold()
-          Text("The file goes up and over the front left corner of the square, comes down, and goes along X to the right and then along Y away from you.")
-          ForEach(["X", "Y", "Z"]) { a in
-            HStack(spacing: 8) { Text(a).frame(width: 12); RadioButton("Moved the right way", checked: true); RadioButton("Moved the wrong way") }
+          HStack(spacing: 6) { Text("Number of the test that you ran"); LineEdit("2").frame(width: 56); Text("It is in the first line and the name of the file.").foregroundStyle(.secondary) }
+          CheckBox("It went much too far, so I stopped it")
+          Text("Answer by where the bit goes over the work: first up, then to the right, then to the back, away from you. When the table moves instead, the table goes the other way: for the bit to go to the back, the table comes toward you.")
+          ForEach(["X, to the right", "Y, to the back", "Z, up first"]) { a in
+            HStack(spacing: 8) { Text(a).frame(width: 90, alignment: .leading); RadioButton("Moved the right way", checked: true); RadioButton("Moved the wrong way") }
           }
           Text("Measure the square on the machine itself, for example with a pen in place of the bit or a ruler beside the spindle. The numbers on the screen of the controller prove nothing.")
+          Text("For Z, read the height in the two waits of 20 seconds over the front left corner; the second is 10 mm lower. Stand a caliper or a ruler beside the spindle before you start, and stay clear while it moves. A caliper reads to a tenth of a millimeter, a ruler only to half of one. HackCAD takes 0.3 mm as right; with a ruler a second test may be needed.")
           HStack(spacing: 6) { Text("Measured width"); LineEdit("50").frame(width: 56); Text("mm"); Text("depth"); LineEdit("50").frame(width: 56); Text("mm") }
+          HStack(spacing: 6) { Text("Z between the waits"); LineEdit("10").frame(width: 56); Text("mm") }
           HStack(spacing: 8) { Text("The circle was round"); RadioButton("Yes", checked: true); RadioButton("No") }
```
