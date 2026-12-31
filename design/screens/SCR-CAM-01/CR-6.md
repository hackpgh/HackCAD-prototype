---
id: SCR-CAM-01.CR-6
target: SCR-CAM-01
kind: correction
version: pending
date: 2026-12-30
issue: "#93"
summary: "as built (#93): the toolbar has a tool for every cut from the top, also Spot, Tap and Countersink; only reliefs, simulation, G-code and the setup sheet are still to come"
pins: [definition@0.12.4]
from: d4de6068cffe
to: ba7b560f0ce6
---

## Clauses

@ E1 edit
~ CAM toolbar | fixed | Job setup, Add setup, Face, Pocket, Contour, {+Spot, +}Drill, Bore,{+ Tap, Countersink,+} Engrave, V-carve, Relief, Simulate, Post G-code, Setup sheet, and Import copper layers in an Electronics project; tools that need a job are unavailable until one exists, with the reason on hover. [-Pocket-]{+Each+} [-and-]{+cut+} [-Contour take-]{+takes+} what is selected in the view; [-the-]{+Relief,+} [-tools-]{+Simulate,+} [-that-]{+Post G-code and Setup sheet+} are not built yet{+ and+} say on hover that they come in a later version

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
-**As built (#92).** A new job already lists what the model asks to be cut, in a safe order; each cut waits for its bit. Pockets and contours have toolpaths, the other kinds follow with #93. The list is narrow: the whole line of a cut, with its bit and state, is on hover and in the line below when the cut is selected. The mark for "out of date" (S4) comes with the simulation (#95).
+**As built (#92).** A new job already lists what the model asks to be cut, in a safe order; each cut waits for its bit. The list is narrow: the whole line of a cut, with its bit and state, is on hover and in the line below when the cut is selected. The mark for "out of date" (S4) comes with the simulation (#95).
+
+**As built (#93).** Every cut from the top has a toolpath and a tool of its own, now also spot drilling, tapping and countersinking. There is no tool for peck drilling, because Drill lifts a deep hole's chips out by itself. Pin holes have no toolpath yet: how deep they go into the board under the blank is not settled. Reliefs follow with #94.
```
