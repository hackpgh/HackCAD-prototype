---
id: R-CAM-002.CR-2
target: R-CAM-002
kind: correction
version: pending
date: 2026-12-28
issue: "#90"
summary: "as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine"
from: 41ab8adfa1f9
to: e99afa1c5a89
---

## Clauses

@ C1 edit
~ A-CAM-1 MUST offer three kinds of stock: the part's bounding box plus a margin in X and Y, an item from the stock library, {+centred below the part, +}and a chosen body.
@ C5 edit
~ A-CAM-1 MUST refuse to create a job whose blank is larger than the machine's X or Y travel, giving both [-sizes.-]{+sizes; a blank as large as the travel fits.+}
@ V1 edit
~ The 20 [-x-]{+×+} 14 in top gives a 21 [-x-]{+×+} 15 in blank that fits, and an oversized blank cannot become a job.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** a 20 x 14 x 0.75 in part in an inch project and a machine with 838 x 431 mm travel.
+**Given** a 20 × 14 × 0.75 in part in an inch project and a machine with 838 × 431 mm travel.
 
@@ -12,2 +12,2 @@
 
-**Then** the blank is 21 x 15 x 0.75 in (533.4 x 381.0 x 19.05 mm) and the fit is "fits".
+**Then** the blank is 21 × 15 × 0.75 in (533.4 × 381.0 × 19.05 mm) and the fit is "fits".
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** the same machine and a 40 x 15 in blank.
+**Given** the same machine and a 40 × 15 in blank.
 
@@ -12,2 +12,2 @@
 
-**Then** it is refused with "40 x 15 in" and "33 x 17 in" in the message; a 16 x 32 in blank (which would fit if turned) is refused too.
+**Then** it is refused with "40 × 15 in" and "33 × 17 in" in the message; a 16 × 32 in blank (which would fit if turned) is refused too.
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,5 +8,5 @@
 
-**Given** the 20 x 14 in part.
+**Given** the 20 × 14 in part.
 
-**When** a margin of -1 mm is set, and then a stock item of 19 x 15 in is chosen.
+**When** a margin of -1 mm is set, and then a stock item of 19 × 15 in is chosen.
 
--- a/TC-4.md
+++ b/TC-4.md
@@ -10,3 +10,3 @@
 
-**When** a profile without travel is chosen, and then a 40 x 15 in blank on the Shapeoko.
+**When** a profile without travel is chosen, and then a 40 × 15 in blank on the Shapeoko.
 
--- a/prose.md
+++ b/prose.md
@@ -2,6 +2,6 @@
 
-- The toolpath engine must offer three kinds of stock: the part's bounding box plus a margin in X and Y, an item from the stock library, and a chosen body.
+- The toolpath engine must offer three kinds of stock: the part's bounding box plus a margin in X and Y, an item from the stock library, centred below the part, and a chosen body.
 - The toolpath engine must default the margin to 12.7 mm (1/2 in) in projects that use inches and 10 mm in others, and must refuse a negative margin.
 - The toolpath engine must refuse a blank that does not contain the part on every side, naming the side and the shortfall.
-- The toolpath engine must refuse to create a job whose blank is larger than the machine's X or Y travel, giving both sizes, and must not turn the blank by itself to make it fit.
+- The toolpath engine must refuse to create a job whose blank is larger than the machine's X or Y travel, giving both sizes, where a blank as large as the travel fits, and must not turn the blank by itself to make it fit.
 - The toolpath engine must allow a job on a profile that has no travel yet, with the fit reported as unknown, never as fitting.
@@ -12,2 +12,4 @@
 
-**Verification.** GoogleTest with the router table's numbers and with oversized, undersized and unknown cases; Qt Test for the dialog's states. The 20 x 14 in top gives a 21 x 15 in blank that fits, and an oversized blank cannot become a job.
+A piece of stock is as thick as the library says. Plywood sold as 3/4 in is 23/32 in thick, so a part of 3/4 in does not fit into it and is refused with the shortfall. The Shapeoko's profile says 406 mm, so a blank of exactly 16 in (406.4 mm) is refused; the message then shows both sizes with enough places to tell them apart.
+
+**Verification.** GoogleTest with the router table's numbers and with oversized, undersized and unknown cases; Qt Test for the dialog's states. The 20 × 14 in top gives a 21 × 15 in blank that fits, and an oversized blank cannot become a job.
```
