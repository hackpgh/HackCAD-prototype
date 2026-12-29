---
id: R-CAM-003.CR-1
target: R-CAM-003
kind: correction
version: pending
date: 2026-12-28
issue: "#90"
summary: "as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine"
from: f62a2a5d5c53
to: c2438c829e01
---

## Clauses

@ C1 edit
~ A-CAM-1 MUST let the zero be set to the top or the bottom of the stock at any of nine positions (four corners, four edge middles, the centre), or to a picked point on the {+surface of the +}stock.
@ C3 edit
~ A-CAM-1 MUST express every coordinate of a setup relative to {+the job's zero as the blank lies in +}that [-setup's zero,-]{+setup,+} with X to the right, Y to the back and Z up.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,4 +2,4 @@
 
-- The toolpath engine must let the zero be set to the top or the bottom of the stock at any of nine positions (four corners, four edge middles, the centre), or to a picked point on the stock, and must default to the top, front-left corner.
-- The toolpath engine must express every coordinate of a setup relative to that setup's zero, with X to the right, Y to the back and Z up.
+- The toolpath engine must let the zero be set to the top or the bottom of the stock at any of nine positions (four corners, four edge middles, the centre), or to a picked point on the surface of the stock, and must default to the top, front-left corner.
+- The toolpath engine must express every coordinate of a setup relative to the job's zero as the blank lies in that setup, with X to the right, Y to the back and Z up.
 - The viewport must draw the zero on the stock as three labelled axes that stay the same size on screen at any zoom.
@@ -10,2 +10,4 @@
 
+A job has one zero. A place such as "top, front-left" is read on the blank as it lies in each setup, so after a flip it is again the corner in front on the left; a picked point stays where it is on the blank. The marker is dragged in the view or set in Job setup. No simulation exists yet; a simulation carries the key of the job it was made from, and the check says "out of date" when that key has changed (#95).
+
 **Verification.** GoogleTest checks coordinates against hand-worked values. Qt Test checks the marker and the explanations. Changing the zero from a corner to the centre moves every coordinate by half of the blank.
```
