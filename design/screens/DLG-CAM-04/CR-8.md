---
id: DLG-CAM-04.CR-8
target: DLG-CAM-04
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): free room measured from the pen and 30 mm in every direction, paper at the third stop, the failed test of another member named, each step opens at its top"
pins: [definition@0.12.4]
from: a517e3e6e245
to: 0eec5d55322b
---

## Clauses

@ E8 edit
~ Air-cut test | generated file | "A 50 mm square, a 50 mm circle and a 20 mm Z move. The spindle stays off, and the shapes are drawn 10 mm above zero.", where to set zero and which free room to measure there with a [-ruler,-]{+ruler from the tip of the pen that draws the square, when the paper comes under it,+} all moves and stops of the file in their order and when to stop it, taking the hands away before resuming, Save test file, then the name, with the number of the test, and the folder of the file with Open folder; "Older test files in this folder: ‹names›. Do not run them. HackCAD does not delete them." when there are [-some-]{+some; above it, when the test of another member failed, what was wrong, who reported it and when, and that the own version is not ready until a new test confirms it+}
@ E9 edit
~ What happened? | member | Once a test file is saved, also on a ready machine: Number of the test that you ran, with "It is in the first line of the file on the controller."; "It went much too far, so I stopped it"; for each axis Moved the right way, or Moved the wrong way, by where the bit goes over the work, with a sentence for a machine whose table moves; the measured width and depth, and Z between stop 2 and stop 3, all unnecessary when the test was stopped; {+that the square is measured after the end of the file; +}The circle was round, Yes or No; Check the result; then what follows from it, for a shared machine that failed [-whether-]{+for+} [-the-]{+whom+} [-others-]{+it+} [-are-]{+is stopped and who still has to be told, or why nobody is+} warned, and, when a bad result could not be saved, that the machine counts as not ready only until HackCAD is closed
@ A1 edit
~ Each step{+ opens at its top, with its heading in sight, wherever the step before was scrolled to; it+} has a heading that is read out with "step 3 of 6"

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -127,9 +127,9 @@
           Text("A 50 mm square, a 50 mm circle and a 20 mm Z move. The spindle stays off, and the shapes are drawn 10 mm above zero.")
-          Text("Take the bit out. Jog X, Y and Z to about the middle of the machine and set the zero of all three there. Then measure the free room with a ruler, whatever is typed in as the travel: 60 mm each way along X and Y, 45 mm up and 30 mm down. With less than 30 mm each way, 30 mm up or 5 mm down, do not run it.")
+          Text("Take the bit out. A pen in its place draws the square. Jog X, Y and Z to about the middle of the machine and set the zero of all three there. Then measure the free room with a ruler from its tip, whatever is typed in as the travel: 60 mm each way along X and Y, 45 mm up and 30 mm down. With less than 30 mm in any direction, do not run it.")
           Text("Keep a hand on the emergency stop. The machine does this:")
-          Text("1. Z goes up 1 mm in about 6 seconds, X goes right 1 mm and Y goes back 1 mm. After each it stands still for 5 seconds. Then it holds at stop 1.")
+          Text("1. Z goes up 1 mm, slowly, X goes right 1 mm and Y goes back 1 mm. After each it stands still for 5 seconds. Then it holds at stop 1.")
           Text("Stop at once if one goes the wrong way, goes much farther than 1 mm, or does not stand still after the first millimeter.")
           Text("2. Z goes up 4 mm, X goes right 4 mm and Y goes back 4 mm. It holds at stop 2. Each is now 5 mm from the zero. End the test if one is more than 6 mm. Read the height of Z.")
-          Text("3. Z goes up 20 mm. It holds at stop 3. Read the height of Z again.")
-          Text("4. It goes to the front-left corner. Z goes down 15 mm. It draws the square and the circle. Z goes up 15 mm.")
+          Text("3. Z goes up 20 mm. It holds at stop 3. Read the height of Z again. If it is 20 mm higher, lay a board with paper under the pen, 15 mm below its tip.")
+          Text("4. It goes to the front-left corner. Z goes down 15 mm. It draws the square and the circle. Z goes up 15 mm. Nothing stops in between: measure the square only after the end of the file.")
           Text("At a stop it stands still until you press resume on the controller. Take your hands away first; the line at the stop says where it goes next. If it moves on by itself at a stop, stop it, and do not cut with files from HackCAD on this machine: it would not hold for a bit change either.")
@@ -152,3 +152,3 @@
           }
-          Text("Measure the square on the machine itself, for example with a pen in place of the bit or a ruler beside the spindle. The numbers on the screen of the controller prove nothing.")
+          Text("Measure the square that the pen drew, after the end of the file. The numbers on the screen of the controller prove nothing.")
           Text("For Z, read the height at stop 2 and at stop 3, while it stands still. The second is 20 mm higher. A ruler reads to about half a millimeter, so HackCAD takes 0.5 mm as right and corrects nothing smaller.")
```
