---
id: R-FEAT-003.CR-1
target: R-FEAT-003
kind: revision
version: 0.10.35
date: 2026-12-17
issue: "#29"
summary: "as built (#29): extrude and push-pull work on one body; a minus on One side turns the direction round; =name makes a parameter in the field; a fraction with a unit is one number; the operation is a drop-down; Esc closes the properties over the view first"
from: 12a9ee3eaec6
to: 9c7bb3582bb6
---

## Clauses

@ C6 edit
~ A-UI-1 MUST start Push-pull with E on a selected face, and make the distance a parameter with {+=name or +}Make [-parameter.-]{+parameter in the field.+}

## Files

```diff
--- a/TC-5.md
+++ b/TC-5.md
@@ -10,4 +10,4 @@
 
-**When** E is pressed, 5 typed, Enter pressed; the distance is right-clicked and Make parameter chosen with the name lift.
+**When** E is pressed, =lift typed, 5 given in the dialog for the new name, and Enter pressed.
 
-**Then** one step "Push-pull 1 · lift = 5" is in the history, and lift is in the Parameters panel.
+**Then** one step Push-pull 1 is in the history, the top is 5 mm higher, lift is in the Parameters panel with 5, used by that step, and one undo removes both.
```
