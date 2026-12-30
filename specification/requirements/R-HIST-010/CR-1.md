---
id: R-HIST-010.CR-1
target: R-HIST-010
kind: correction
version: 0.21.4
date: 2026-12-30
issue: 402
summary: "audit (#402): a failure without a text shows a general explanation, the kernel's words stand under Details"
from: e637946a56d6
to: e889d3112416
---

## Clauses

@ C6 edit
~ A-HELP-1 [-MUST-]{+MUST,+} [-fall-]{+for+} [-back-]{+a+} [-to-]{+failure+} [-"This-]{+that+} [-step-]{+has no text of its own, say "<step>+} could not be [-built"-]{+built."+} with{+ a general explanation, offer+} Edit, Suppress and [-Undo for a code without a text,-]{+Undo,+} and [-write-]{+show+} the kernel's message [-to-]{+only+} [-the-]{+under+} [-log only.-]{+Details.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-**Then** each has a step name, a cause of one sentence and no words such as BRep, TopoDS or exception; lengths read "5 mm" and "0.197 in"; the unknown code gives "This step could not be built".
+**Then** each has a step name, a cause of one sentence and no words such as BRep, TopoDS or exception; lengths read "5 mm" and "0.197 in"; the unknown code gives "<step> could not be built." with the general explanation.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A click on a red step opens a card that says what failed and why in two short sentences with real numbers: "Fillet 2 could not be built. The radius 5 mm is larger than the 3 mm wall beside this edge." The first button is a fix. When a single size is too large, HackCAD looks in the background for the largest one that works, with at most 8 trials in 2 s (assumed). It rounds that value down to what the project displays, builds the step with it once, and only then offers "Try 1.5 mm". If the search ends without a value, that button is left out. For a fillet that works at no size it offers a chamfer. Edit, Suppress and Undo last change always follow. Kernel messages go to the log, never to the member; an unknown error has a plain general text. The card does not block the window, and it moves on if the fix makes a later step fail.
+**Requirement.** A click on a red step opens a card that says what failed and why in two short sentences with real numbers: "Fillet 2 could not be built. The radius 5 mm is larger than the 3 mm wall beside this edge." The first button is a fix. When a single size is too large, HackCAD looks in the background for the largest one that works, with at most 8 trials in 2 s (assumed). It rounds that value down to what the project displays, builds the step with it once, and only then offers "Try 1.5 mm". If the search ends without a value, that button is left out. For a fillet that works at no size it offers a chamfer. Edit, Suppress and Undo last change always follow. What the kernel said stands under Details; an unknown error has a plain general text. The card does not block the window, and it moves on if the fix makes a later step fail.
 
```
