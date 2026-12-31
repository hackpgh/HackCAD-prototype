---
id: R-HIST-008.CR-1
target: R-HIST-008
kind: revision
version: pending
date: 2026-12-30
issue: "#424"
summary: "as built (#424): a sketch on a face catches the corners of the body, and seven rough edges of the tutorials"
from: d298ae5b8021
to: 881647fc7aff
---

## Clauses

@ C9 insert after C8
+ A-UI-1 MUST leave the rollback bar where it was before the double-click when a step before it is opened.
@ C10 insert after C9
+ A-UI-1 MUST put the keyboard in the first field of a step that is opened, and of a tool once what it works on is picked, unless another field is being typed in.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: A double-click leaves the bar
+verifies: [C9, C6]
+---
+
+Framework: Qt Test, `timeline_test`.
+
+**Given** a part of three steps with the bar at the end, then with the bar between two steps.
+
+**When** a step before the bar is double-clicked, and then one behind it.
+
+**Then** the first opens and the bar is where it was; the second opens with the bar at that step; a single click still rolls back.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Typing at once
+verifies: [C10]
+---
+
+Framework: Qt Test, `viewport_step_edit_test` and `viewport_shell_test`, in a wide and a narrow window.
+
+**Given** a part with one step of each tool.
+
+**When** each step is opened with a double-click; and Shell is started and a face picked.
+
+**Then** the keyboard is in the first field of the panel, and a typed number goes there.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The History bar lists the steps of the active part in build order with icon, name and key value ("Fillet 2 · r_top = 12"). New steps are numbered per tool, with the next number never used in that part, so "Fillet 2" never means two different steps; the member can rename them. A click rolls the history back to a step, a double-click edits it, and Roll to end returns. The position of the rollback bar belongs to the part, is saved with it, and can be undone. Only the steps before the bar are built, and normally they come from the cache. A step made while rolled back is inserted at the bar, and later steps follow it when the history is rolled forward. A sketch that is not fully defined, and the first step built on it, carry a blue dot; they work normally. With the keyboard, Left and Right move between steps, Enter edits and Space suppresses.
+**Requirement.** The History bar lists the steps of the active part in build order with icon, name and key value ("Fillet 2 · r_top = 12"). New steps are numbered per tool, with the next number never used in that part, so "Fillet 2" never means two different steps; the member can rename them. A click rolls the history back to a step, a double-click edits it, and Roll to end returns. A double-click leaves the bar where it was, although its first click rolls back; a step behind the bar is rolled to, so that it can be opened. An opened step takes what is typed in its first field at once. The position of the rollback bar belongs to the part, is saved with it, and can be undone. Only the steps before the bar are built, and normally they come from the cache. A step made while rolled back is inserted at the bar, and later steps follow it when the history is rolled forward. A sketch that is not fully defined, and the first step built on it, carry a blue dot; they work normally. With the keyboard, Left and Right move between steps, Enter edits and Space suppresses.
 
```
