---
id: R-PRM-005.CR-1
target: R-PRM-005
kind: correction
version: 0.10.10
date: 2026-12-16
issue: "#22"
summary: "as built (#22): keys of a new row, order and groups in the menu, what stays when the panel closes; only Variants and the links to profiles still wait"
from: dadeff789d24
to: 41c70faddafe
---

## Clauses

@ C11 insert after C10
+ A-UI-1 MUST keep a row that is being typed when the panel closes or the project changes, and show it again when the panel opens.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: What is typed stays
+verifies: [C11]
+---
+
+Framework: Qt Test.
+
+**Given** wall = 2, with "3 + " typed in the field of its value.
+
+**When** the project changes by a command from elsewhere, the panel is closed and opened again, and 1 and Enter are typed.
+
+**Then** "3 + " was still in the field after each of these, wall stayed 2 until Enter, and then it is 4. A new row with only a name keeps it when the focus goes elsewhere.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Typing yes or no as a value makes a switch. Parameters can be put in named groups, such as System and Bin, and dragged between them. Removing a group keeps its parameters. A change takes effect on Enter or on leaving the field, and the model rebuilds. A row that cannot be worked out is red with the reason. The search field filters by name, and an empty table says how to start.
+Typing yes or no as a value makes a switch. Parameters can be put in named groups, such as System and Bin, and dragged between them. Removing a group keeps its parameters. A change takes effect on Enter or on leaving the field, and the model rebuilds. A row that cannot be worked out is red with the reason. The search field filters by name, and an empty table says how to start. What is being typed is not lost when the panel closes or an undo changes the list: the row is still there when the panel opens again.
 
@@ -12 +12,2 @@
 - TC-4 (Qt Test): Empty, and removing a group.
+- TC-5 (Qt Test): What is typed stays.
```
