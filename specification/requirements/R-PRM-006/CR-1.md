---
id: R-PRM-006.CR-1
target: R-PRM-006
kind: correction
version: 0.10.10
date: 2026-12-16
issue: "#22"
summary: "as built (#22): keys of a new row, order and groups in the menu, what stays when the panel closes; only Variants and the links to profiles still wait"
from: d00eefa7bd41
to: 33657c9d2ce2
---

## Clauses

@ C10 insert after C9
+ A-UI-1 MUST make no parameter and ask nothing when a field with an unknown name is left without Enter, and keep the text with the reason under it.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: A name needs Enter
+verifies: [C10]
+---
+
+Framework: Qt Test.
+
+**Given** a field with the value 10.
+
+**When** wal * 2 is typed, with no parameter wal, and the field is left without Enter.
+
+**Then** nothing was asked, no parameter was made, the field still reads wal * 2 with "wal is not a parameter yet. Press Enter to make it, or pick another name" under it, and 10 stays in use.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-If the name does not exist yet, pressing Enter asks "r_corner is new. Value?" with the field's former value filled in. Give a value, and the parameter is created in the project and drives the field, as one undo step. Several new names are asked for one by one. Esc creates nothing. Text that is refused stays in the field with the reason below it.
+If the name does not exist yet, pressing Enter asks "r_corner is new. Value?" with the field's former value filled in. Give a value, and the parameter is created in the project and drives the field, as one undo step. Several new names are asked for one by one. Esc creates nothing, and neither does leaving the field without Enter: a mistyped name never becomes a parameter by itself. Text that is refused stays in the field with the reason below it.
 
@@ -13 +13,2 @@
 - TC-5 (Qt Test): Refused text stays.
+- TC-6 (Qt Test): A name needs Enter.
```
