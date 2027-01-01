---
id: R-ELEC-012.CR-1
target: R-ELEC-012
kind: correction
version: pending
date: 2026-12-31
issue: "#118"
summary: "as built (#118): Assist leaves connections to parts that are not on the board and names them, and offers unlocking or a second layer until jumpers are built"
from: 984fa0c73bfe
to: 0e8b37d72ed1
---

## Clauses

@ C5 edit
~ A-ELEC-2 MUST leave the board unchanged and return the nets in the way when it cannot route a connection of the chosen [-net.-]{+net; a connection to a part that is not on the board yet is left open and named, and does not stop the others.+}
@ C8 edit
~ A-UI-1 MUST add the result as one undo step with unlocked traces, or name the nets in the way and offer [-Make-]{+what+} [-jumper.-]{+can help: unlocking the traces in the way, or a second copper layer (Make jumper is not built yet, #129).+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 Given a one-layer board where a locked trace of net GND from edge to edge separates two pads of net SDA, when SDA is assisted, then the result names GND and the board is byte-identical to before.
-Given the same board with two layers, then SDA is routed with two vias.
+Given the same board with two layers, then SDA is routed on the other layer without a via, as pads go through the board; with three such traces, on the top, the bottom and the top layer in turn, it is routed with two vias.
 Given a two-layer board with a path on the same side that is 1.4 times the shortest, then no via is used.
--- a/TC-4.md
+++ b/TC-4.md
@@ -7,3 +7,3 @@
 Qt Test.
-Given the handheld controller board with 22 airwires, when each net is selected and Assist is clicked, then the result line ends at "0 errors · 0 unrouted", and one undo brings back the airwires of the last net only.
-Given a net without a path, then the hint bar names the nets in the way and Make jumper is offered.
+Given the game controller board without its traces (31 airwires), when each net is selected and Assist is clicked, then the result line ends at "0 errors · 0 unrouted", and one undo brings back the airwires of the last net only.
+Given a net without a path, then the hint bar names the nets in the way and unlocking them or a second copper layer is offered; each of the two leads to a routed net with 0 errors.
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 
-If there is no path, the board stays exactly as it was and the message names the nets in the way, with Make jumper as the next step. A successful route is one undo step, and its bends can be moved afterwards.
+If there is no path, the board stays exactly as it was and the message names the nets in the way, with a button that unlocks those traces and looks again, or one that adds a second copper layer. Make jumper joins them with #129. A trace drawn by hand is locked, so it makes room only after it was unlocked. A successful route is one undo step, and its bends can be moved afterwards.
 
```
