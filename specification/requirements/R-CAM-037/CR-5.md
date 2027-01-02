---
id: R-CAM-037.CR-5
target: R-CAM-037
kind: revision
version: pending
date: 2027-01-01
issue: "#101"
summary: Heights far from the zero and heights in another unit than the machine's are asked about once for the whole map, and an answer given twice is called so (#101)
from: 42f1363f0f7a
to: fd6565b60e06
---

## Clauses

@ C22 edit
~ A-CAM-1 MUST ask for a confirmation when a height differs by more than 0.3 mm from what the points around it suggest, when two neighbouring points differ by more than 0.5 mm, and when the measured surface at the zero of the job, or where the grid is nearest to it, is more than 0.3 mm from 0, with 0.005 mm more for each mm between that place and the zero, up to 0.6 mm; MUST {+ask once for the whole map, when all points are known, when a height is more than 0.6 mm from 0, and when heights other than 0 were entered in another unit than the one of the machine, with one of them in both units; MUST +}name the height and what was entered with its unit; MUST block posting while a question is open; and MUST ask again after any height was changed, loaded or cleared.

## Files

```diff
--- /dev/null
+++ b/TC-15.md
@@ -0,0 +1,13 @@
+---
+id: TC-15
+title: An even slope in the wrong unit
+verifies: [C22]
+---
+
+**Runner.** GoogleTest (core); Qt Test (shell)
+
+**Given** a board whose copper falls evenly by 0.05 mm over its length, every height of it typed in inches on a machine in mm, on a grid of 5 x 3 and of 7 x 5; heights typed in mm on a machine in inches; heights of which one or two are in the other unit; and boards that stay within 0.6 mm of the zero, entered in the unit of the machine.
+
+**When** the job is posted, for real and as a dry run, each question is confirmed, the project is written and read again, the same answer is given twice, and a height is changed.
+
+**Then** each map in another unit gives no file and is asked about once for its unit, with an example in both units; one with a height more than 0.6 mm from 0 is asked about once for that, and not a second time when it does not fit the zero either; the boards within the limit are not asked about; the answers stay in the project; the second answer is told that it was confirmed already; after the change all is asked again.
```
