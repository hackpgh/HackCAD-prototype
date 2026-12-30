---
id: R-LIB-015.CR-2
target: R-LIB-015
kind: revision
version: pending
date: 2026-12-30
issue: "#409"
summary: "as built (#409): the parts list counts copies of a part by the settings that change its shape, so that two lengths are two lines, and says what was changed from the size"
from: 0f9594efb1d9
to: 59d0ceeccf3f
---

## Clauses

@ C6 insert after C5
+ A-LIB-1 MUST count copies of one part, size and process on one line of the parts list when the settings that change the shape of the part itself, such as its length, have equal values, however they were written, and on separate lines when they differ; a setting that changes only what the part cuts into its host, such as how deep its screws go, MUST NOT separate them.
@ C7 insert after C6
+ A-LIB-1 MUST give on a line of the parts list the value of each such setting that was changed from the size.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: Two lengths of one part
+verifies: [C3, C6, C7]
+---
+
+Framework: GoogleTest.
+
+**Given** V-slot rails 2040 of one size, inserted with the lengths 300 mm, 500 mm, 30 cm, a parameter worth 300 mm, and as the size has it (500 mm); and a T-track and a washer that are bought.
+
+**When** the parts list and the cut list are read; a rail gets another depth of its screw holes; the parameter is set to 400 mm; one length is patterned three times and the other mirrored, and Keep linked is then switched off; one track gets another length than its size, and one washer another depth.
+
+**Then** the parts list has one line for each length, with 300 mm three times and 500 mm twice, and the cut list says the same; the other depth adds to the line of its length; the rail with the parameter moves to a line of 400 mm; the copies of the pattern, the mirror and the unlinked mirror count on the line of their own length; the line of the changed track gives its length, that of the unchanged one nothing, and the two washers are one line.
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **An unlinked copy (SRC-45).** Switching Keep linked off makes a mirrored part independent of its original. It is still the same bought part in the same place, so its holes and its line in the parts list stay (C5).
+
+**Two lengths are two lines.** Two rails of 300 mm and one of 500 mm are bought and cut as such, so the list has "300 mm, 2" and "500 mm, 1" (C6). What counts is the value: 300 mm, 30 cm and a parameter worth 300 mm are the same rail, and values less than 0.01 mm apart are equal. Which settings separate lines follows from the file of the part: those that its own steps use, directly or through another setting. In the built-in library these are the lengths of profiles, rails, belts and track and the bore of pulleys and idlers. The depth of the holes for its screws shapes only the host. A line also says what was changed, so that two lines of the same size can be told apart (C7).
```
