---
id: R-PRM-009.CR-1
target: R-PRM-009
kind: correction
version: 0.9.1
date: 2026-12-15
issue: "#23"
summary: "as built (#23): scopes, outside values and sets of parameters, with the panel and the paste window"
from: fe90eef82cea
to: 56dfe635e8b9
---

## Clauses

@ C9 insert after C8
+ A-PRM-1 MUST refuse to add, rename or move a parameter when a formula would lose its value by it, and name the places, only the first three and how many more there are when there are more than four.
@ C10 insert after C9
+ A-PRM-1 MUST refuse to move or rename a parameter when a name in a formula would then stand for another parameter.
@ C11 insert after C10
+ A-PRM-1 MUST refuse a formula that goes round in a circle through parameters of several scopes, and show the circle.
@ C12 insert after C11
+ A-DOC-1 MUST delete a part's own parameters together with the part, as one undo step.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: A name keeps its meaning
+verifies: [C9, C10]
+---
+
+Framework: GoogleTest.
+
+**Given** gap = 1 in the project and 3 in Back, slot = gap * 2 in Back, and lid_t = gap + 1 mm in the project.
+
+**When** slot is moved to the project; lid_t is moved to Back, and then to Front; a parameter of Back is renamed to a name of the project that a formula in Back uses; a parameter wall that Front uses too is moved to Back.
+
+**Then** the first two are refused and say which gap is meant; lid_t in Front is still 2 mm; the new name is refused; the last is refused with the place in Front.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Circles
+verifies: [C11]
+---
+
+Framework: GoogleTest.
+
+**Given** a = 1 in the project, the setting length = a * 2 of the part Back, and b = Back.length + 1 mm in the project.
+
+**When** a is set to b; a parameter a = b + 1 mm is added in Back.
+
+**Then** the first is refused with the circle and changes nothing; the second is 4 mm, because the two called a are different parameters.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: A part is deleted
+verifies: [C12]
+---
+
+Framework: GoogleTest.
+
+**Given** the part Back with rib_t and the setting length, and half = Back.length / 2 in the project.
+
+**When** Back is deleted; half becomes 25 mm, and Back is deleted again; then one undo.
+
+**Then** the first is refused and names half; the second removes both parameters of Back; the undo brings them back with the part.
--- a/prose.md
+++ b/prose.md
@@ -3,2 +3,6 @@
 New parameters go to the project unless a part is chosen. A parameter can be moved between the two when nothing that uses it would be left without a value. In the panel the project comes first, then each part with its own values, then the printer, the material and the library parts. A part's value that hides a project value says so.
+
+A part's own value may hide a value of the project on purpose: a new one with the same name is used in that part from then on. Moving and renaming never do this silently. They are refused when a name in a formula would then stand for another value, and the message names the places. A parameter that has the same name in another scope is left alone by renaming and deleting. Deleting a part takes its own parameters along, and one undo brings them all back.
+
+In a project file the project's scope is called `document`, as before; a part's parameters carry the part's ID. Files from before parts had parameters of their own open unchanged. The scope template (C1) waits for parts made from templates: nothing supplies such values yet.
 
@@ -12 +16,4 @@
 - TC-4 (Qt Test): The panel's order.
+- TC-5 (GoogleTest): A name keeps its meaning.
+- TC-6 (GoogleTest): Circles.
+- TC-7 (GoogleTest): A part is deleted.
```
