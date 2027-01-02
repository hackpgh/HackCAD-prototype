---
id: R-CAM-037.CR-3
target: R-CAM-037
kind: revision
version: pending
date: 2027-01-01
issue: "#101"
summary: One named spot where Z is set, also after a bit change; a height that stands out is confirmed or measured again; points that are cut away are marked; a map that cannot be read stays on; 0.01 mm more depth than the copper; the side and how the blank lies are named where heights are taken (#101)
from: 5c63d8ff65b9
to: ee0301783fe3
---

## Clauses

@ meta.design
- [SCR-CAM-05.E6, DLG-CAM-06.E1, DLG-CAM-06.E2, DLG-CAM-06.E3, DLG-CAM-06.E4, DLG-CAM-06.E5, DLG-CAM-06.E6, DLG-CAM-06.E7, DLG-CAM-06.S1, DLG-CAM-06.S2, DLG-CAM-06.S3, DLG-CAM-06.S4, DLG-CAM-06.S5, DLG-CAM-06.I2, DLG-CAM-06.I3, DLG-CAM-06.A1]
+ [SCR-CAM-05.E6, DLG-CAM-06.E1, DLG-CAM-06.E2, DLG-CAM-06.E3, DLG-CAM-06.E4, DLG-CAM-06.E5, DLG-CAM-06.E6, DLG-CAM-06.E7, DLG-CAM-06.S1, DLG-CAM-06.S2, DLG-CAM-06.S3, DLG-CAM-06.S4, DLG-CAM-06.S5, DLG-CAM-06.S6, DLG-CAM-06.E8, DLG-CAM-06.E9, DLG-CAM-06.I2, DLG-CAM-06.I3, DLG-CAM-06.A1]
@ C6 edit
~ A-CAM-1 MUST accept results from a file with exactly X, Y and Z per line,{+ in this order,+} from the zero of the setup, or typed values, each in mm or inch as the member says.
@ C21 insert after C20
+ A-CAM-3 MUST name one spot where Z is set before measuring, before the cut and after every bit change that is set by hand, in the dialog, the probing file, the setup sheet, the posting notes, the heading of the file and beside each such stop that comes before a cut which follows the map, and MUST refuse the map when that spot is cut away or a clamp stands there.
@ C22 insert after C21
+ A-CAM-1 MUST ask for a confirmation of a height that differs by more than 0.3 mm from what the points around it suggest, and MUST count it as missing for posting until it is confirmed or measured again.
@ C23 insert after C22
+ A-CAM-1 MUST mark a point that lies nearer to a place cut away before than the radius of the bit and 0.1 mm, and A-CAM-3 MUST write no probing file while a point is marked.
@ C24 insert after C23
+ A-CAM-1 MUST keep a height map on, without heights, when it cannot be read from the project, and say so.
@ C25 insert after C24
+ A-CAM-1 MUST ask for a depth of at least the copper and 0.01 mm while the height map is on.
@ C26 insert after C25
+ A-CAM-3 MUST give the lowest and the highest height in mm, and in inches too for a machine in inches, in the posting notes and the heading of the file.
@ C27 insert after C26
+ A-CAM-1 MUST name the setup and how the blank lies in it where heights are typed and loaded.

## Files

```diff
--- /dev/null
+++ b/TC-10.md
@@ -0,0 +1,13 @@
+---
+id: TC-10
+title: Points that are cut away
+verifies: [C23]
+---
+
+**Runner.** GoogleTest (core); Qt Test (shell)
+
+**Given** holes and an outline that an earlier setup or an earlier operation cuts, on and beside a point of the grid.
+
+**When** the points are read and a probing file is asked for.
+
+**Then** a point nearer than the radius of the bit and 0.1 mm is marked with the operation that cuts it, no probing file is given, and a point farther away is free.
--- /dev/null
+++ b/TC-11.md
@@ -0,0 +1,13 @@
+---
+id: TC-11
+title: A height map that cannot be read
+verifies: [C24]
+---
+
+**Runner.** GoogleTest (core); Qt Test (shell)
+
+**Given** projects in which "on" is no boolean, a key beside the heights is misspelt, or the heights are damaged.
+
+**When** the project is opened and the job is posted.
+
+**Then** the map stays on without heights, the reason is said, and no G-code is given until the points are measured again or the map is turned off.
--- /dev/null
+++ b/TC-12.md
@@ -0,0 +1,13 @@
+---
+id: TC-12
+title: Deeper than the copper
+verifies: [C25]
+---
+
+**Runner.** GoogleTest (core); Qt Test (shell)
+
+**Given** copper of 0.035 mm and a height map that is on.
+
+**When** the depth is 0.035 mm and then 0.045 mm.
+
+**Then** the first is refused with the least depth in words, the second is cut, and without a map the first is accepted as before.
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: One named spot for Z
+verifies: [C21, C27]
+---
+
+**Runner.** GoogleTest (core); Qt Test (shell)
+
+**Given** a two-sided board with holes, pins and a height map, on machines with and without a sensor for the bits, and boards with a clamp, a hole or a cut at the zero.
+
+**When** the heights are measured, the setup sheet is read and the job is posted.
+
+**Then** the dialog, the probing file, the sheet, the notes, the heading and each stop for a bit before a levelled isolation name the same spot; files without a map keep every byte; a spot that cannot be touched is refused; the setup and how the blank lies stand where heights are typed and loaded.
--- /dev/null
+++ b/TC-9.md
@@ -0,0 +1,13 @@
+---
+id: TC-9
+title: A height that stands out
+verifies: [C22, C26]
+---
+
+**Runner.** GoogleTest (core); Qt Test (shell)
+
+**Given** a flat board and a twisted one, each with one height of −0.05 that was typed in inches instead of mm, typed or loaded, at the edge, in a corner and in the middle.
+
+**When** the job is posted, the height is confirmed, one beside it changes, and it is measured again.
+
+**Then** no G-code is given before it is confirmed or measured again; a change beside it takes the confirmation back; the twisted board alone is not asked about; the lowest and the highest height stand in mm in the notes and the heading, in inches too for a machine in inches.
--- a/prose.md
+++ b/prose.md
@@ -6,5 +6,11 @@
 - As a probe block the G-code post must accept only the one line `G38.2 Z{probe_depth} F{probe_feed}`, with G90, G94 and G4 beside it. It must write no probing file for a machine whose setup is not finished, and must read each probing file back before it is given out.
-- The toolpath engine must accept results from a file with exactly X, Y and Z per line, from the zero of the setup, or typed values, each in mm or inch as the member says. It must refuse results that are not finite, that do not match the grid within 0.5 mm, or that are more than 1.5 mm from zero.
+- The toolpath engine must accept results from a file with exactly X, Y and Z per line, in this order, from the zero of the setup, or typed values, each in mm or inch as the member says. It must refuse results that are not finite, that do not match the grid within 0.5 mm, or that are more than 1.5 mm from zero.
 - The toolpath engine must take heights as counted from Z zero, upwards positive, after the scale and the direction of the machine's Z axis, and must refuse a height map while Z zero is not on top of the blank.
 - The toolpath engine must correct Z by bilinear interpolation between the points, dividing moves so that the error is at most 0.01 mm, and must apply the height map only to isolation cuts. Every move of an isolation through the air must stay above the copper as measured, also at a place that is 1.5 mm high.
+- The G-code post must name one spot where Z is set: before measuring, before the cut and after every bit change that is set by hand. It must do so in the dialog, the probing file, the setup sheet, the posting notes, the heading of the file and beside each such stop that comes before a cut which follows the map. It must refuse the map when that spot is cut away or a clamp stands there.
+- The toolpath engine must ask for a confirmation of a height that differs by more than 0.3 mm from what the points around it suggest. Until it is confirmed or measured again, it counts as missing for posting.
+- The toolpath engine must mark a point that lies nearer to a place cut away before than the radius of the bit and 0.1 mm. The G-code post must write no probing file while a point is marked.
+- While the height map is on, the toolpath engine must ask for a depth of at least the copper and 0.01 mm.
+- The toolpath engine must name the setup and how the blank lies in it where heights are typed and loaded. The G-code post must give the lowest and the highest height in mm, and in inches too for a machine in inches.
+- The toolpath engine must keep a height map on, without heights, when it cannot be read from the project, and say so.
 - The toolpath engine must not extrapolate beyond the grid; the job is refused when isolation lies outside it.
@@ -15,3 +21,3 @@
 
-**As built.** The probing move is G38.2, which goes towards the blank, stops on contact and reports an error when there was none (linuxcnc.org/docs/html/gcode/g-code.html#gcode:g38, and for Grbl 1.1 alarm 5 of its interface description at github.com/gnea/grbl/wiki, checked 2027-01-01). G38.3, which goes on without an error, is refused. Its feed is 50 mm/min, an assumed value. No profile that HackCAD ships is marked as having a probe, because none was confirmed on a machine, so all of them use the manual steps. Lines with nine numbers, as a log of LinuxCNC has them, and the `[PRB:` lines of Grbl are refused with a sentence, because they count from other zeros. The zero at the machine itself cannot be seen by HackCAD: when a member sets it again there without a change in the job, only the text in the dialog warns.
+**As built.** The probing move is G38.2, which goes towards the blank, stops on contact and reports an error when there was none (linuxcnc.org/docs/html/gcode/g-code.html#gcode:g38, and for Grbl 1.1 alarm 5 of its interface description at github.com/gnea/grbl/wiki, checked 2027-01-01). G38.3, which goes on without an error, is refused. Its feed is 50 mm/min, an assumed value. No profile that HackCAD ships is marked as having a probe, because none was confirmed on a machine, so all of them use the manual steps. Lines with nine numbers, as a log of LinuxCNC has them, and the `[PRB:` lines of Grbl are refused with a sentence, because they count from other zeros. The zero at the machine itself cannot be seen by HackCAD: when a member sets it again there without a change in the job, HackCAD can only say where to do it. Z may be set again, as every bit change needs it, but at the same spot and in the same way. The 0.3 mm for a height that stands out and the 0.1 mm beside a cut are values of our own. In a grid of 2 x 2 points nothing tells which of them is wrong, so all four are asked about.
 
```
