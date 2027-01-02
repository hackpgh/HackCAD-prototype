---
id: R-CAM-037.CR-6
target: R-CAM-037
kind: revision
version: pending
date: 2027-01-01
issue: "#101"
summary: The text for readers names the questions about the unit and about heights far from the zero, and what is still taken without a question (#101)
from: fd6565b60e06
to: 09b3071e37e1
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -10,3 +10,5 @@
 - The G-code post must name one spot where Z is set: before measuring, before the cut and after every bit change that is set by hand. It must do so in the dialog, the probing file, the setup sheet, the posting notes, the heading of the file and beside each such stop that comes before a cut which follows the map. It must refuse the map when that spot is cut away or a clamp stands there.
-- The toolpath engine must ask for a confirmation in three cases: a height differs by more than 0.3 mm from what the points around it suggest; two neighbouring points differ by more than 0.5 mm; or the measured surface at the zero of the job is more than 0.3 mm from 0. When the zero lies outside the grid, the nearest place of the grid counts, and the limit grows by 0.005 mm for each mm between them, up to 0.6 mm. The question must name the height and what was entered, with its unit. There is no G-code while a question is open, and any change of a height asks again.
+- The toolpath engine must ask for a confirmation in three cases: a height differs by more than 0.3 mm from what the points around it suggest; two neighbouring points differ by more than 0.5 mm; or the measured surface at the zero of the job is more than 0.3 mm from 0. When the zero lies outside the grid, the nearest place of the grid counts, and the limit grows by 0.005 mm for each mm between them, up to 0.6 mm.
+- Once all points are known, the toolpath engine must ask once for the whole map when a height is more than 0.6 mm from 0, and once when heights other than 0 were entered in another unit than the machine's, with one of them in both units.
+- Each question must name the height and what was entered, with its unit. There is no G-code while a question is open, and any change of a height asks again.
 - The toolpath engine must refuse heights, results and confirmations that were entered for another number of columns or rows than the grid has now, and must change nothing then.
@@ -22,3 +24,3 @@
 
-**As built.** The probing move is G38.2, which goes towards the blank, stops on contact and reports an error when there was none (linuxcnc.org/docs/html/gcode/g-code.html#gcode:g38, and for Grbl 1.1 alarm 5 of its interface description at github.com/gnea/grbl/wiki, checked 2027-01-01). G38.3, which goes on without an error, is refused. Its feed is 50 mm/min, an assumed value. No profile that HackCAD ships is marked as having a probe, because none was confirmed on a machine, so all of them use the manual steps. Lines with nine numbers, as a log of LinuxCNC has them, and the `[PRB:` lines of Grbl are refused with a sentence, because they count from other zeros. The zero at the machine itself cannot be seen by HackCAD: when a member sets it again there without a change in the job, HackCAD can only say where to do it. Z may be set again, as every bit change needs it, but at the same spot and in the same way. The limits of the three questions and the 0.1 mm beside a cut are values of our own. The questions about the zero and the neighbours were added after a safety review, because a whole block of heights in the wrong unit agrees with itself. A board that is tilted by 0.3 mm over its length is not asked about. A wrong sign on all heights of a board that is nearly flat cannot be detected, so the dialog says which sign lower copper has. In a grid of 2 x 2 points nothing tells which of them is wrong, so all four are asked about.
+**As built.** The probing move is G38.2, which goes towards the blank, stops on contact and reports an error when there was none (linuxcnc.org/docs/html/gcode/g-code.html#gcode:g38, and for Grbl 1.1 alarm 5 of its interface description at github.com/gnea/grbl/wiki, checked 2027-01-01). G38.3, which goes on without an error, is refused. Its feed is 50 mm/min, an assumed value. No profile that HackCAD ships is marked as having a probe, because none was confirmed on a machine, so all of them use the manual steps. Lines with nine numbers, as a log of LinuxCNC has them, and the `[PRB:` lines of Grbl are refused with a sentence, because they count from other zeros. The zero at the machine itself cannot be seen by HackCAD: when a member sets it again there without a change in the job, HackCAD can only say where to do it. Z may be set again, as every bit change needs it, but at the same spot and in the same way. The limits of the questions and the 0.1 mm beside a cut are values of our own. The questions about the zero and the neighbours were added after a safety review, because a whole block of heights in the wrong unit agrees with itself. The questions about the unit and about heights far from 0 followed a later review, because an even slope in the wrong unit has no point that stands out. What does not fit the zero and what is far from 0 are asked in one question. In calculated trials with 5 x 3 points, an error that makes the board look flatter was taken without a question up to 0.4 mm at one point and 0.8 mm when all were shifted alike. Heights read in inches and left on mm are 25 times too small, and nothing asks about them. A board that is tilted by 0.3 mm over its length is not asked about. A wrong sign on all heights of a board that is nearly flat cannot be detected, so the dialog says which sign lower copper has. In a grid of 2 x 2 points nothing tells which of them is wrong, so all four are asked about.
 
```
