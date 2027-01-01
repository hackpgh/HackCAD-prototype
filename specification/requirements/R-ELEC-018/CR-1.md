---
id: R-ELEC-018.CR-1
target: R-ELEC-018
kind: correction
version: pending
date: 2027-01-01
issue: "#129"
summary: "As built (#129): Promote reads the breadboard into the circuit, names the rails and makes a milled board or a perfboard, a jumper hops over what is in the way, 0.2 in for the night light instead of 0.3 in, belongs to the board and not to the library, and Assist offers it where it finds no way"
from: 1daf0571d525
to: 7337c03ecfbb
---

## Clauses

@ C1 edit
~ [-A-LIB-1-]{+A-ELEC-1+} MUST provide [-a -]jumper [-pad part-]{+pads+} with a 0.9 mm drill and a 2.0 mm copper ring, both changeable per [-machine,-]{+machine and per jumper,+} that can be placed by hand [-like-]{+on+} [-any-]{+a+} [-part.-]{+board for the net that is lit.+}
@ C2 edit
~ A-ELEC-2 MUST turn a selected [-airwire, trace-]{+airwire+} or [-overlap-]{+trace+} into a jumper: two jumper pads joined by a straight wire on the parts side, with the rest of the connection routed in copper at the board's rules.{+ An overlap is a selection of its own only with #132.+}
@ C3 edit
~ A-ELEC-2 MUST choose the pads' distance as the smallest multiple of 0.1 in (2.54 mm) for which {+it finds places where +}both pads and the remaining copper meet the [-rules.-]{+rules, with the wire along the board's width or height and without moving other traces; a length with less than about 0.2 mm of spare room can be passed over.+}
@ C7 edit
~ A-ELEC-1 MUST include a jumper's holes in the drill list, its pads in the copper, and its wire with its length in the [-BOM-]{+BOM;+} [-and-]{+the+} build [-sheet.-]{+sheet follows with R-ELEC-047.+}
@ C11 edit
~ A-EVAL-1 MUST build a jumper in the 3D board as a wire body 1 mm above the parts [-side.-]{+side, with legs through the board.+}
@ V1 edit
~ Making the night light's 5V airwire a jumper adds J1 with pads [-0.3-]{+0.2+} in apart, gives 10 of 10 connections and passes the design check.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -7,2 +7,3 @@
 GoogleTest.
-Given the stored night light board with 9 of 10 connections, where 5V is cut off by one 0.6 mm D2 trace, when the 5V airwire is made a jumper, then J1 exists with pads 7.62 mm apart (0.3 in), 10 of 10 connections are made, the design check has 0 errors, the drill list has 12 holes of 0.9 mm, and the BOM has one jumper of 0.3 in.
+Given the stored night light board with 9 of 10 connections, where 5V is cut off by one 0.6 mm D2 trace, when the 5V airwire is made a jumper, then J1 exists with pads 5.08 mm apart (0.2 in), 10 of 10 connections are made, the design check has 0 errors, the drill list has 10 holes of 0.9 mm (8 before), and the BOM has one jumper of 0.2 in.
+And the milling job drills both holes, and no isolation pass cuts into the two pads.
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 Given a fixture where a 2.5 in wide area without room for a pad separates two pads, when a jumper is asked for, then it is refused and the board is unchanged.
-Given J1 of 0.3 in and a 0 Ω resistor with a span of 0.2 to 1.2 in, when the swap is made, then J1 is gone from the jumper list, the resistor is in the BOM and the connection is still made; with a length of 0.1 in the swap is refused.
+Given J1 of 0.2 in and a 0 Ω resistor with a span of 0.2 to 1.2 in, when the swap is made, then J1 is gone from the jumper list, the resistor is in the BOM and the connection is still made; with a length of 0.1 in the swap is refused.
 And the schematic and breadboard of the night light are the same before and after the jumper, and its 3D board has 7 component bodies, with J1's wire 1 mm above the parts side.
--- a/TC-4.md
+++ b/TC-4.md
@@ -7,2 +7,2 @@
 Qt Test.
-Given the board of TC-1, when the 5V airwire is clicked and J is pressed, then the tree shows "J1 jumper", a dashed arc is drawn, the panel reads 0.3 in, and the line reads "0 errors · 0 unrouted"; one undo removes it all.
+Given the board of TC-1, when the 5V airwire is clicked and J is pressed, then the tree shows "J1 jumper", a dashed arc is drawn, the panel reads 0.2 in, and the line reads "0 errors · 0 unrouted"; one undo removes it all.
--- a/prose.md
+++ b/prose.md
@@ -1,5 +1,5 @@
-**Requirement.** A jumper is a short wire soldered on the parts side that hops over a trace. Make jumper (J) works on a selected airwire, trace or overlap. HackCAD adds two jumper pads (a 0.9 mm hole in a 2.0 mm copper ring), joins them with a wire, and routes the rest of the connection in copper.
+**Requirement.** A jumper is a short wire soldered on the parts side that hops over a trace. Make jumper (J) works on a selected airwire or trace; overlaps follow with #132. HackCAD adds two jumper pads (a 0.9 mm hole in a 2.0 mm copper ring), joins them with a wire, and routes the rest of the connection in copper.
 
 - The pads are as close together as the rules allow, in steps of 0.1 in, so a pre-cut wire fits. The longest jumper is 2.0 in. If none fits, nothing changes and the reason is given.
-- Jumpers are parts named J1, J2 and so on, with their length shown. Their holes go to the drill job, their pads into the copper, and their wires into the parts list and build sheet.
+- Jumpers are parts named J1, J2 and so on, with their length shown. Their holes go to the drill job, their pads into the copper, and their wires into the parts list (and the build sheet, when there is one).
 - Use 0 Ω resistor swaps the wire for a resistor of that span.
@@ -7,6 +7,6 @@
 - Make trace turns a jumper back into copper if there is a path; otherwise the jumper stays and the message says what is in the way.
-- Jumper pads can also be placed by hand before routing.
+- A jumper can also be placed by hand: light a net and right-click an empty place of the board. Its pads can have another ring and drill, for one jumper in its panel or for all new ones in the setup of the machine.
 - In 3D a jumper is a wire 1 mm above the board.
 
-For the night light's 5V connection, the result is J1 with its pads 0.3 in apart, and all 10 connections are made.
+For the night light's 5V connection, the result is J1 with its pads 0.2 in apart, and all 10 connections are made.
 
@@ -14,2 +14,12 @@
 
+**As built (#129).**
+
+- The paper said 0.3 in for the night light. Two rings of 2.0 mm beside one trace of 0.6 mm, with 0.4 mm of gap on both sides, need 3.4 mm, so 0.2 in (5.08 mm) is the shortest that fits.
+- A jumper belongs to the board and not to the circuit. It is therefore not in the library: there it would be a part of the schematic (C8).
+- Swapped for a resistor it is numbered as one, such as R3, and back again J1. The resistor has the size and the lead span (0.2 to 1.2 in) of the resistor in the library.
+- The wire is drawn 0.644 mm thick, which is 22 AWG ([American wire gauge](https://en.wikipedia.org/wiki/American_wire_gauge), after ASTM B258, checked 2027-01-01). The papers name no wire; 22 AWG is a choice of our own.
+- A placed jumper cannot be dragged; delete it and place it again. Tidy routing leaves the traces of a net with a jumper as they are. A wire over a part or over another wire is an error of the design check.
+- Assist never adds a jumper by itself. Where it finds no way it offers Make jumper.
+- A board linked from KiCad takes no jumpers.
+
 **Verification.** Core tests make and undo jumpers on a fixture board. A shell test does step 10 of the tutorial.
```
