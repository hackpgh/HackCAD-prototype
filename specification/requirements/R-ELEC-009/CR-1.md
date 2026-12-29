---
id: R-ELEC-009.CR-1
target: R-ELEC-009
kind: correction
version: pending
date: 2026-12-28
issue: 116
summary: "as built (#116): the bit is typed at the board and kept with it, a typed value that a new bit cannot make gives way to the smallest"
from: 835602034bb0
to: 8e0ea11c1dce
---

## Clauses

@ C4 edit
~ A-ELEC-1 MUST work the rules out again when the [-machine, -]bit or{+ its+} cutting depth changes,{+ set a typed value that the new bit cannot make to the smallest one,+} and report traces that no longer meet [-them-]{+the rules+} without changing them.
@ C8 insert after C7
+ A-ELEC-1 MUST keep the bit with the board: its kind (V-bit or end mill), the angle and tip width of a V-bit or the diameter of an end mill, and the cutting depth, as the member types them.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: Changing and typing rules
-verifies: [C4, C5, C6]
+verifies: [C4, C5, C6, C8]
 ---
@@ -10 +10,3 @@
 When the clearance is set to 0.5 mm with the 30° bit, then it is accepted; when it is set to 0.3 mm, then the result is `below_bit_minimum` with 0.40.
+When the board has the clearance 0.5 mm and the bit is changed to the 60° one, then the clearance is 0.75 mm.
+When the project is saved and opened, then the board has the same bit.
--- a/prose.md
+++ b/prose.md
@@ -9,3 +9,5 @@
 
-Changing the machine, bit or depth changes the rules. Existing traces are not altered, but those that no longer fit are listed. A member can ask for more room, never for less. Without a bit the board uses 0.6 and 0.4 mm and says they are not checked. The panel shows where the numbers come from: "From the 30° V-bit at 0.1 mm".
+The member types the bit at the board: its kind, angle, tip width or diameter, and depth. The bits of the machine are not used yet, because HackCAD has no tool library until CAM is built.
+
+Changing the bit or depth changes the rules. A width or clearance that was typed and that the new bit cannot make becomes the smallest one. Existing traces are not altered, but those that no longer fit are listed. A member can ask for more room, never for less. Without a bit the board uses 0.6 and 0.4 mm and says they are not checked. The panel shows where the numbers come from: "From the 30° V-bit at 0.1 mm".
 
```
