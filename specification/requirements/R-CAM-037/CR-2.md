---
id: R-CAM-037.CR-2
target: R-CAM-037
kind: revision
version: pending
date: 2027-01-01
issue: "#101"
summary: "as built (#101): one map for each side, the zero and the direction of the heights, moves through the air, the probe block and its file, and the checks of the posted file"
from: 13a228d49e29
to: 5c63d8ff65b9
---

## Clauses

@ meta.design
- [SCR-CAM-05.E6, DLG-CAM-06.E1, DLG-CAM-06.E2, DLG-CAM-06.E3, DLG-CAM-06.E4, DLG-CAM-06.E5, DLG-CAM-06.S1, DLG-CAM-06.S2, DLG-CAM-06.I2]
+ [SCR-CAM-05.E6, DLG-CAM-06.E1, DLG-CAM-06.E2, DLG-CAM-06.E3, DLG-CAM-06.E4, DLG-CAM-06.E5, DLG-CAM-06.E6, DLG-CAM-06.E7, DLG-CAM-06.S1, DLG-CAM-06.S2, DLG-CAM-06.S3, DLG-CAM-06.S4, DLG-CAM-06.S5, DLG-CAM-06.I2, DLG-CAM-06.I3, DLG-CAM-06.A1]
@ C3 edit
~ A-CAM-3 MUST use the manual Z-touch steps [-otherwise.-]{+otherwise, and MUST offer them on a machine with a probe too.+}
@ C6 edit
~ A-CAM-1 MUST accept results from a file with {+exactly +}X, Y and Z per line, {+from the zero of the setup, +}or typed [-values.-]{+values, each in mm or inch as the member says.+}
@ C12 edit
~ A-CAM-3 MUST discard the [-height-]{+measured+} [-map-]{+heights and say why+} when the zero, the [-blank-]{+blank, the machine, the side that lies up, the clamps and pins, the board+} or the [-machine-]{+grid+} changes.
@ C13 insert after C12
+ A-CAM-1 MUST keep one height map for each setup, so that the heights of one side are never used for the other.
@ C14 insert after C13
+ A-CAM-1 MUST take heights as counted from Z zero, upwards positive, after the scale and the direction of the machine's Z axis, and MUST refuse a height map while Z zero is not on top of the blank.
@ C15 insert after C14
+ A-CAM-1 MUST keep every move of an isolation through the air above the copper as measured, also at a place that is 1.5 mm high.
@ C16 insert after C15
+ A-CAM-3 MUST stop the probing program with an error when a probing move ends without contact.
@ C17 insert after C16
+ A-CAM-3 MUST accept as a probe block only the one line G38.2 Z{probe_depth} F{probe_feed}, with G90, G94 and G4 beside it.
@ C18 insert after C17
+ A-CAM-3 MUST write no probing file for a machine whose setup is not finished, and MUST read each probing file back before it is given out.
@ C19 insert after C18
+ A-CAM-3 MUST check the posted isolation against the measured surface and refuse the file when it does not follow it.
@ C20 insert after C19
+ A-CAM-3 MUST follow the map in a dry run too, in the air above it.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Two sides and the zero
+verifies: [C13, C14]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a job with isolation on both sides; machines in mm, in inch, with a Z axis that counts down and with a scale; a job with Z zero at the bottom of the blank.
+
+**When** heights are measured on the first side, loaded on the second, and posted on each machine.
+
+**Then** the second side has none of its own until it is measured, a file of the other side is refused, every machine cuts the same depth below the copper, and the job with its zero at the bottom gets no height map.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Through the air, the posted file and the dry run
+verifies: [C15, C19, C20]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a map with all points 1.5 mm high, and a tilted one.
+
+**When** the job is posted, posted as a dry run, and a line of the posted isolation is changed.
+
+**Then** no move through the air touches the copper, the dry run stays above it, and the changed file is refused.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: The probing file
+verifies: [C3, C16, C17, C18]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a probe block with G38.2, blocks with G38.3, two probing moves, another depth or a spindle start, and a machine whose setup is not finished.
+
+**When** the height map is started on each.
+
+**Then** only the first gives a file, it reads back with all points, a damaged one is found, a point without contact stops the program, and the others say why the points are measured by hand.
--- a/prose.md
+++ b/prose.md
@@ -2,9 +2,12 @@
 
-- The toolpath engine must offer a grid of 5 x 3 points by default, from 2 x 2 to 20 x 20, over the area to be isolated.
-- The G-code post must write a probing file only for a profile with probe support and a probe block in its template, and must use the manual Z-touch steps otherwise.
-- The G-code post must move between probe points at the safe height, and must limit each probing move to 3 mm below zero, with the spindle off.
-- The toolpath engine must accept results from a file with X, Y and Z per line, or typed values, and must refuse results that are not finite, that do not match the grid within 0.5 mm, or that are more than 1.5 mm from zero.
-- The toolpath engine must correct Z by bilinear interpolation between the points, dividing moves so that the error is at most 0.01 mm, and must apply the height map only to isolation cuts.
+- The toolpath engine must offer a grid of 5 x 3 points by default, from 2 x 2 to 20 x 20, over the area to be isolated, and must keep one height map for each setup, so that the heights of one side are never used for the other.
+- The G-code post must write a probing file only for a profile with probe support and a probe block in its template. It must use the manual Z-touch steps otherwise, and must offer them on a machine with a probe too.
+- The G-code post must move between probe points at the safe height, and must limit each probing move to 3 mm below zero, with the spindle off. The program must stop with an error when a probing move ends without contact.
+- As a probe block the G-code post must accept only the one line `G38.2 Z{probe_depth} F{probe_feed}`, with G90, G94 and G4 beside it. It must write no probing file for a machine whose setup is not finished, and must read each probing file back before it is given out.
+- The toolpath engine must accept results from a file with exactly X, Y and Z per line, from the zero of the setup, or typed values, each in mm or inch as the member says. It must refuse results that are not finite, that do not match the grid within 0.5 mm, or that are more than 1.5 mm from zero.
+- The toolpath engine must take heights as counted from Z zero, upwards positive, after the scale and the direction of the machine's Z axis, and must refuse a height map while Z zero is not on top of the blank.
+- The toolpath engine must correct Z by bilinear interpolation between the points, dividing moves so that the error is at most 0.01 mm, and must apply the height map only to isolation cuts. Every move of an isolation through the air must stay above the copper as measured, also at a place that is 1.5 mm high.
 - The toolpath engine must not extrapolate beyond the grid; the job is refused when isolation lies outside it.
-- The G-code post must block posting while a height map is on and incomplete, and must discard the height map when the zero, the blank or the machine changes.
+- The G-code post must check the posted isolation against the measured surface and refuse the file when it does not follow it. In a dry run it must follow the map too, in the air above it.
+- The G-code post must block posting while a height map is on and incomplete. It must discard the measured heights and say why when the zero, the blank, the machine, the side that lies up, the clamps and pins, the board or the grid changes.
 
@@ -12,2 +15,4 @@
 
+**As built.** The probing move is G38.2, which goes towards the blank, stops on contact and reports an error when there was none (linuxcnc.org/docs/html/gcode/g-code.html#gcode:g38, and for Grbl 1.1 alarm 5 of its interface description at github.com/gnea/grbl/wiki, checked 2027-01-01). G38.3, which goes on without an error, is refused. Its feed is 50 mm/min, an assumed value. No profile that HackCAD ships is marked as having a probe, because none was confirmed on a machine, so all of them use the manual steps. Lines with nine numbers, as a log of LinuxCNC has them, and the `[PRB:` lines of Grbl are refused with a sentence, because they count from other zeros. The zero at the machine itself cannot be seen by HackCAD: when a member sets it again there without a change in the job, only the text in the dialog warns.
+
 **Verification.** GoogleTest with a tilted plane and wrong results; a manual test on the machine. On a tilted test plane, the isolation's depth below the surface stays the same over the whole board.
```
