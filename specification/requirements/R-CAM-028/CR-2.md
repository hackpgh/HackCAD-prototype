---
id: R-CAM-028.CR-2
target: R-CAM-028
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: What HackCAD does not read in the files of a board is named or refused, and what the member has to check before and after the cut is said (#100)
from: 1fd704f4b296
to: 44028c9d568a
---

## Clauses

@ C9 insert after C8
+ A-DRW-1 MUST add for a job with an isolation the checks of a circuit board: the blank flat and measured, dust extraction and a mask, and the nets tested with a meter afterwards.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: The sheet of a circuit board
+verifies: [C7, C9]
+---
+
+**Runner.** Qt Test (shell)
+
+**Given** a job with an isolation and holes, and a job without an isolation.
+
+**When** their sheets are made.
+
+**Then** the first has the box "For a circuit board" with the flat blank, the dust and the meter, on one page; the second has no such box.
--- a/prose.md
+++ b/prose.md
@@ -8,2 +8,3 @@
 - The drawing engine must fit two setups and eight bits on one Letter or A4 page at a text size of at least 9 pt, and must number the pages if more are needed.
+- The drawing engine must add for a job with an isolation the checks of a circuit board: the blank flat and measured, dust extraction and a mask, and the nets tested with a meter afterwards.
 
@@ -11,3 +12,3 @@
 
-**As built.** The sheet is drawn by the app window from the answer of the G-code post, and its preview is the page that is printed. The pictures become smaller before a second page is begun. The sheet names the files that were saved last; before that it says that they are not saved yet. That the pins need the most room below the zero is checked in the core.
+**As built.** The sheet is drawn by the app window from the answer of the G-code post, and its preview is the page that is printed. The pictures become smaller before a second page is begun. The sheet names the files that were saved last; before that it says that they are not saved yet. That the pins need the most room below the zero is checked in the core. The checks of a circuit board stand in a box of their own, so that the page of every other job stays as it is (#100).
 
```
