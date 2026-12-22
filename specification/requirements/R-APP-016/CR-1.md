---
id: R-APP-016.CR-1
target: R-APP-016
kind: correction
version: 0.20.13
date: 2026-12-21
issue: "#64"
summary: "as built (#64): the hint row ends a tool's hint with its key and holds up to three choice buttons; a recommended value has its reason under it; the error coach fills the card DLG-MODEL-01 with the measured cause, Try <largest size that builds>, the count of later steps and a Details toggle; no coach line, learned hints, slow-preview note, pictures or F1 yet; TC-1 is a Qt test of each built tool's first hint"
from: a654cebc8c24
to: a2ba4eca03c9
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,6 +6,6 @@
 
-GoogleTest over the register of tools and workspaces.
+Qt Test over the register of tools and the workspaces (hints_test).
 
-**Given** every registered tool with its declared states, and every workspace.
-**When** the hint for each is requested.
-**Then** each gives one sentence of at most 90 characters, and each tool with a shortcut includes it in its first hint.
+**Given** every built tool of the register, started with nothing selected, and every workspace with no tool active, in a project with a part and in an empty one.
+**When** the hint bar is read for each.
+**Then** each gives one sentence of at most 90 characters (what follows " · " counts as part of it), and the hint of each tool with a shortcut includes it after " · ".
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,2 +10,2 @@
 **When** S is pressed; then the Top plane is clicked; then Extrude is started with nothing selected.
-**Then** the hint asks for a plane or face; within 100 ms of the click it names the first drawing action; and Extrude asks for a profile with no dialog open.
+**Then** the hint asks for a plane or face; within 100 ms of the click it names the first drawing action; and Extrude, started once the sketch is finished, asks for a region and ends with " · E", with no dialog open.
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,4 +8,4 @@
 
-**Given** a new project, and a test tool that recommends the value 3 with the reason "fits the M3 screw" and offers the choices "Yes", "No" and "Always".
-**When** every panel in each workspace is opened, and then the tool is started.
-**Then** every empty panel has a text of at least two words and an action; "fits the M3 screw" is under the value; and the three buttons are in the hint bar and report the one that is clicked.
+**Given** a new project, and, in a project with a part, a test tool that puts a value field into the properties panel recommending "3 mm" with the reason "fits the M3 screw", asks "Use the size of the hole?" and offers the choices "Yes", "No" and "Always".
+**When** each workspace is shown, and then the tool is started.
+**Then** every text that says a panel, tree or list is empty ("No …", "Nothing …"; not the answer of a search) is followed by " · " and an action of at least two words; "fits the M3 screw" is under the value; and the three buttons are in the hint bar and report the one that is clicked.
```
