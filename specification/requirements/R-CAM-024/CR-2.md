---
id: R-CAM-024.CR-2
target: R-CAM-024
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96), after a review: files left from earlier posts are named, arcs say from where their centre counts, names of files differ for certain, a scale is a factor, commands that may hide a spindle start are refused, and any change of the profile that changes a file makes a dry run due again"
from: 5c02c0d789f9
to: 84444f027c50
---

## Clauses

@ C15 replace
- A-CAM-3 MUST apply the profile's axis directions and scales to every coordinate.
+ A-CAM-3 MUST apply the profile's axis directions and scales to every coordinate, where a scale is the factor by which the wanted way is multiplied: 100/98 for an axis that goes only 98 mm when it is told 100.
@ C23 insert after C21
+ A-CAM-3 MUST write G91.1, by which the centre of an arc counts from its start, before the first movement and after every bit change where the controller is known to have it, and MUST NOT write it otherwise.
@ C24 insert after C23
+ A-CAM-3 MUST give every file of a post a name of its own, and MUST write no file when two names differ only in upper and lower case.

## Files

```diff
--- /dev/null
+++ b/TC-10.md
@@ -0,0 +1,13 @@
+---
+id: TC-10
+title: Scale of an axis
+verifies: [C15]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a pocket whose path reaches 92 mm in X, on a machine with the scale 100/98 on X.
+
+**When** it is posted.
+
+**Then** the file says 93.878 there.
--- /dev/null
+++ b/TC-11.md
@@ -0,0 +1,13 @@
+---
+id: TC-11
+title: Centres of arcs
+verifies: [C23]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a job with arcs and a bit change, for Grbl and for the generic controller.
+
+**When** it is posted for each.
+
+**Then** the file for Grbl has G91.1 before G90 at the start and after the bit change, and the other has none.
--- /dev/null
+++ b/TC-12.md
@@ -0,0 +1,13 @@
+---
+id: TC-12
+title: Names of files
+verifies: [C24]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** setups named "Top 3", "Top" and "Top".
+
+**When** the job is posted; then two files named "a.nc" and "A.nc" are to be saved.
+
+**Then** the three files have three names, and of the two nothing is saved.
--- a/prose.md
+++ b/prose.md
@@ -12,4 +12,7 @@
 - The G-code post must apply the profile's axis directions and scales to every coordinate, must swap G2 and G3 when an odd number of the axes in the arc's plane is reversed, and must write arcs as straight moves within 0.005 mm when the scales of those two axes differ.
+- A scale is the factor by which the wanted way is multiplied. An axis that goes only 98 mm when it is told to go 100 mm needs 100/98.
+- The G-code post must write G91.1, by which the centre of an arc counts from its start, before the first movement and after every bit change where the controller is known to have it. It must not write it otherwise.
 - The G-code post must read its finished text back with a separate interpreter, treating the template's bit-change and probe blocks as unknown movement after which the position must be stated again, and must write no file when any position differs from the plan by more than 0.01 mm, when a coordinate is beyond the checked extent, or when the text breaks any of this requirement's rules of movement.
 - The G-code post must write all files of a post or none, replacing existing files only after the member agrees.
+- The G-code post must give every file of a post a name of its own, and must write no file when two names differ only in upper and lower case.
 - The app window must propose the space's CNC folder for saving and let the member choose another.
@@ -18,3 +21,3 @@
 
-**As built.** The moves of a file are the moves that were simulated, with the way up, across and down between the cuts, so the simulation also looks at those. The highest point of the stock at a place is taken as the top of the blank as it came, also where an earlier cut took wood away. That costs some time and never makes a fast move lower. When a file with the same name is there, the member can replace it, take a new name or cancel. A file is checked by reading it back; that finds an error of HackCAD, not a machine that is set up otherwise than its profile says.
+**As built.** The moves of a file are the moves that were simulated, with the way up, across and down between the cuts, so the simulation also looks at those. The highest point of the stock at a place is taken as the top of the blank as it came, also where an earlier cut took wood away. That costs some time and never makes a fast move lower. When a file with the same name is there, the member can replace it, take a new name or cancel. A file is checked by reading it back; that finds an error of HackCAD, not a machine that is set up otherwise than its profile says. Grbl 1.1 has G91.1 and counts that way in any case (github.com/gnea/grbl, gcode.c, checked 2026-12-31). The generic form does not have the command, as not every controller knows it, so its arcs need a controller that counts centres from the start of the arc.
 
```
