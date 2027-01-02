---
id: R-CAM-037.CR-4
target: R-CAM-037
kind: revision
version: pending
date: 2027-01-01
issue: "#101"
summary: Heights that do not fit the zero and steps between neighbours need a confirmation, heights belong to one grid, and a height where the copper is cut away blocks the G-code (#101)
from: ee0301783fe3
to: 42f1363f0f7a
---

## Clauses

@ meta.design
- [SCR-CAM-05.E6, DLG-CAM-06.E1, DLG-CAM-06.E2, DLG-CAM-06.E3, DLG-CAM-06.E4, DLG-CAM-06.E5, DLG-CAM-06.E6, DLG-CAM-06.E7, DLG-CAM-06.S1, DLG-CAM-06.S2, DLG-CAM-06.S3, DLG-CAM-06.S4, DLG-CAM-06.S5, DLG-CAM-06.S6, DLG-CAM-06.E8, DLG-CAM-06.E9, DLG-CAM-06.I2, DLG-CAM-06.I3, DLG-CAM-06.A1]
+ [SCR-CAM-05.E6, DLG-CAM-06.E1, DLG-CAM-06.E2, DLG-CAM-06.E3, DLG-CAM-06.E4, DLG-CAM-06.E5, DLG-CAM-06.E6, DLG-CAM-06.E7, DLG-CAM-06.S1, DLG-CAM-06.S2, DLG-CAM-06.S3, DLG-CAM-06.S4, DLG-CAM-06.S5, DLG-CAM-06.S6, DLG-CAM-06.S7, DLG-CAM-06.E8, DLG-CAM-06.E9, DLG-CAM-06.I2, DLG-CAM-06.I3, DLG-CAM-06.A1]
@ C22 replace
- A-CAM-1 MUST ask for a confirmation of a height that differs by more than 0.3 mm from what the points around it suggest, and MUST count it as missing for posting until it is confirmed or measured again.
+ A-CAM-1 MUST ask for a confirmation when a height differs by more than 0.3 mm from what the points around it suggest, when two neighbouring points differ by more than 0.5 mm, and when the measured surface at the zero of the job, or where the grid is nearest to it, is more than 0.3 mm from 0, with 0.005 mm more for each mm between that place and the zero, up to 0.6 mm; MUST name the height and what was entered with its unit; MUST block posting while a question is open; and MUST ask again after any height was changed, loaded or cleared.
@ C23 edit
~ A-CAM-1 MUST mark a point that lies nearer to a place cut away before than the radius of the bit and 0.1 mm, and A-CAM-3 MUST write no probing file while a point is [-marked.-]{+marked and no G-code while a marked point has a height.+}
@ C28 insert after C27
+ A-CAM-1 MUST refuse heights, results and confirmations that were entered for another number of columns or rows than the grid has now, and change nothing.

## Files

```diff
--- a/TC-10.md
+++ b/TC-10.md
@@ -10,4 +10,4 @@
 
-**When** the points are read and a probing file is asked for.
+**When** the points are read, a probing file is asked for, and a job with a height at such a point is posted.
 
-**Then** a point nearer than the radius of the bit and 0.1 mm is marked with the operation that cuts it, no probing file is given, and a point farther away is free.
+**Then** a point nearer than the radius of the bit and 0.1 mm is marked with the operation that cuts it, no probing file and no G-code is given, and the refusal says how to go on; a point farther away is free.
--- /dev/null
+++ b/TC-13.md
@@ -0,0 +1,13 @@
+---
+id: TC-13
+title: Heights that do not fit the zero or each other
+verifies: [C22]
+---
+
+**Runner.** GoogleTest (core); Qt Test (shell)
+
+**Given** a board 100 mm long on a grid of 5 x 3 with the zero at its corner and in its middle: all 15 heights typed in inches by mistake, the first or the last 5 or 10 of them, every height at -1.2 or 1.2 mm, and a board that is tilted by 0.3 mm over its length.
+
+**When** the job is posted, each question is confirmed, and then a height is changed, loaded or cleared.
+
+**Then** each wrong board gives no file, and the question names the height with the number and the unit that were entered; the tilted board is not asked about; once all is confirmed the file is written; after any change it is asked again.
--- /dev/null
+++ b/TC-14.md
@@ -0,0 +1,13 @@
+---
+id: TC-14
+title: Heights for the points of another grid
+verifies: [C28]
+---
+
+**Runner.** GoogleTest (core); Qt Test (shell)
+
+**Given** a height, a file and a confirmation that were entered for 5 columns and 3 rows.
+
+**When** they arrive after the grid became 3 columns and 5 rows, also by undo and redo, or after the dialog was closed and opened again before the answer.
+
+**Then** each is refused, the grid as it is now is named, and no height changes.
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,3 +8,3 @@
 
-**Given** files with 14 points, a NaN, a point 2 mm off the grid, and one at -2.4 mm; and a grid smaller than the copper.
+**Given** files with 14 points, a NaN, a point 2 mm off the grid, and one at -2.4 mm, and one with a heading such as "Ypos Xpos Zpos"; and a grid smaller than the copper.
 
@@ -12,2 +12,2 @@
 
-**Then** each is refused, and the point is named; the last is refused for lying outside.
+**Then** each is refused, and the point or the order of the columns is named; the last is refused for lying outside.
--- a/prose.md
+++ b/prose.md
@@ -10,4 +10,5 @@
 - The G-code post must name one spot where Z is set: before measuring, before the cut and after every bit change that is set by hand. It must do so in the dialog, the probing file, the setup sheet, the posting notes, the heading of the file and beside each such stop that comes before a cut which follows the map. It must refuse the map when that spot is cut away or a clamp stands there.
-- The toolpath engine must ask for a confirmation of a height that differs by more than 0.3 mm from what the points around it suggest. Until it is confirmed or measured again, it counts as missing for posting.
-- The toolpath engine must mark a point that lies nearer to a place cut away before than the radius of the bit and 0.1 mm. The G-code post must write no probing file while a point is marked.
+- The toolpath engine must ask for a confirmation in three cases: a height differs by more than 0.3 mm from what the points around it suggest; two neighbouring points differ by more than 0.5 mm; or the measured surface at the zero of the job is more than 0.3 mm from 0. When the zero lies outside the grid, the nearest place of the grid counts, and the limit grows by 0.005 mm for each mm between them, up to 0.6 mm. The question must name the height and what was entered, with its unit. There is no G-code while a question is open, and any change of a height asks again.
+- The toolpath engine must refuse heights, results and confirmations that were entered for another number of columns or rows than the grid has now, and must change nothing then.
+- The toolpath engine must mark a point that lies nearer to a place cut away before than the radius of the bit and 0.1 mm. The G-code post must write no probing file while a point is marked, and no G-code while a marked point has a height.
 - While the height map is on, the toolpath engine must ask for a depth of at least the copper and 0.01 mm.
@@ -21,3 +22,3 @@
 
-**As built.** The probing move is G38.2, which goes towards the blank, stops on contact and reports an error when there was none (linuxcnc.org/docs/html/gcode/g-code.html#gcode:g38, and for Grbl 1.1 alarm 5 of its interface description at github.com/gnea/grbl/wiki, checked 2027-01-01). G38.3, which goes on without an error, is refused. Its feed is 50 mm/min, an assumed value. No profile that HackCAD ships is marked as having a probe, because none was confirmed on a machine, so all of them use the manual steps. Lines with nine numbers, as a log of LinuxCNC has them, and the `[PRB:` lines of Grbl are refused with a sentence, because they count from other zeros. The zero at the machine itself cannot be seen by HackCAD: when a member sets it again there without a change in the job, HackCAD can only say where to do it. Z may be set again, as every bit change needs it, but at the same spot and in the same way. The 0.3 mm for a height that stands out and the 0.1 mm beside a cut are values of our own. In a grid of 2 x 2 points nothing tells which of them is wrong, so all four are asked about.
+**As built.** The probing move is G38.2, which goes towards the blank, stops on contact and reports an error when there was none (linuxcnc.org/docs/html/gcode/g-code.html#gcode:g38, and for Grbl 1.1 alarm 5 of its interface description at github.com/gnea/grbl/wiki, checked 2027-01-01). G38.3, which goes on without an error, is refused. Its feed is 50 mm/min, an assumed value. No profile that HackCAD ships is marked as having a probe, because none was confirmed on a machine, so all of them use the manual steps. Lines with nine numbers, as a log of LinuxCNC has them, and the `[PRB:` lines of Grbl are refused with a sentence, because they count from other zeros. The zero at the machine itself cannot be seen by HackCAD: when a member sets it again there without a change in the job, HackCAD can only say where to do it. Z may be set again, as every bit change needs it, but at the same spot and in the same way. The limits of the three questions and the 0.1 mm beside a cut are values of our own. The questions about the zero and the neighbours were added after a safety review, because a whole block of heights in the wrong unit agrees with itself. A board that is tilted by 0.3 mm over its length is not asked about. A wrong sign on all heights of a board that is nearly flat cannot be detected, so the dialog says which sign lower copper has. In a grid of 2 x 2 points nothing tells which of them is wrong, so all four are asked about.
 
```
