---
id: R-CAM-025.CR-2
target: R-CAM-025
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96), after a review: files left from earlier posts are named, arcs say from where their centre counts, names of files differ for certain, a scale is a factor, commands that may hide a spindle start are refused, and any change of the profile that changes a file makes a dry run due again"
from: 91c258042701
to: 86ebae928041
---

## Clauses

@ C14 insert after C13
+ A-PROF-1 MUST refuse a command of which HackCAD does not know whether it starts the spindle, also when the profile lists it as known, and MUST refuse M3 and M4 outside the blocks that start the spindle.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Hidden spindle starts
+verifies: [C14]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a profile that lists M13, M14, M98 and M103 as known.
+
+**When** each of them, M3 or M4 stands in any block that does not start the spindle, also as M03, M013 or m13.
+
+**Then** the template is refused with the block, the line and the command; and a dry-run file that has one all the same is not saved.
--- a/prose.md
+++ b/prose.md
@@ -10,2 +10,3 @@
 - The profile store must refuse a template that holds `!`, `~` or `?` anywhere, also in a comment; with a command that neither the maker of its controller names nor the profile lists as known; or with a block other than the bit change and the probe that moves the machine or its zero away from the job.
+- The profile store must refuse a command of which HackCAD does not know whether it starts the spindle, also when the profile lists it as known. It must refuse M3 and M4 outside the blocks that start the spindle.
 - The G-code post must turn `!`, `~` and `?` in every text from the member into plain characters before writing them into a comment.
@@ -14,3 +15,3 @@
 
-**As built.** Two kinds of controller are known: a generic one, with the commands of the generic template only, and Grbl 1.1, with the commands that its makers list. Grbl takes lines of up to 80 characters, does not know M6, G43 or canned cycles, and obeys `!`, `~` and `?` at once wherever they stand, also in a comment (github.com/gnea/grbl, documentation and source of version 1.1, checked 2026-12-31). A profile can name further commands that its controller or sending program takes. A template with a fault is named with its block and line; an unknown block is named without a line.
+**As built.** Two kinds of controller are known: a generic one, with the commands of the generic template only, and Grbl 1.1, with the commands that its makers list. Grbl takes lines of up to 80 characters, does not know M6, G43 or canned cycles, and obeys `!`, `~` and `?` at once wherever they stand, also in a comment (github.com/gnea/grbl, documentation and source of version 1.1, checked 2026-12-31). A profile can name further commands that its controller or sending program takes, but only those whose effect HackCAD knows: G43, G64, G92.2, G92.3, G97, G98, G99, M6 and M7 besides those of the two controllers. M13, M14, macros and calls of other programs are refused however they are written, as M013 or m13 too. A template with a fault is named with its block and line; an unknown block is named without a line.
 
```
