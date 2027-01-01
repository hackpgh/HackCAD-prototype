---
id: R-ELEC-012.CR-2
target: R-ELEC-012
kind: correction
version: pending
date: 2027-01-01
issue: "#129"
summary: "As built (#129): Promote reads the breadboard into the circuit, names the rails and makes a milled board or a perfboard, a jumper hops over what is in the way, 0.2 in for the night light instead of 0.3 in, belongs to the board and not to the library, and Assist offers it where it finds no way"
from: 0e8b37d72ed1
to: a83d6ec5356f
---

## Clauses

@ C8 edit
~ A-UI-1 MUST add the result as one undo step with unlocked traces, or name the nets in the way and offer what can help: unlocking the traces in the way, [-or -]a second copper [-layer-]{+layer,+} [-(Make-]{+or+} [-jumper-]{+Make+} [-is not built yet, #129).-]{+jumper.+}

## Files

```diff
--- a/TC-4.md
+++ b/TC-4.md
@@ -8,2 +8,2 @@
 Given the game controller board without its traces (31 airwires), when each net is selected and Assist is clicked, then the result line ends at "0 errors · 0 unrouted", and one undo brings back the airwires of the last net only.
-Given a net without a path, then the hint bar names the nets in the way and unlocking them or a second copper layer is offered; each of the two leads to a routed net with 0 errors.
+Given a net without a path, then the hint bar names the nets in the way and unlocking them, a second copper layer or Make jumper is offered; each of them leads to a routed net with 0 errors.
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 
-If there is no path, the board stays exactly as it was and the message names the nets in the way, with a button that unlocks those traces and looks again, or one that adds a second copper layer. Make jumper joins them with #129. A trace drawn by hand is locked, so it makes room only after it was unlocked. A successful route is one undo step, and its bends can be moved afterwards.
+If there is no path, the board stays exactly as it was and the message names the nets in the way, with a button that unlocks those traces and looks again, one that adds a second copper layer, and Make jumper. A trace drawn by hand is locked, so it makes room only after it was unlocked. A successful route is one undo step, and its bends can be moved afterwards.
 
```
