---
id: R-PRM-011.CR-1
target: R-PRM-011
kind: correction
version: 0.9.1
date: 2026-12-15
issue: "#23"
summary: "as built (#23): scopes, outside values and sets of parameters, with the panel and the paste window"
from: 2e272bf9683d
to: 07cbded59a67
---

## Clauses

@ C8 insert after C7
+ A-PRM-1 MUST treat names that differ only in capitals as the same name, and leave out a parameter that the target has with the same kind and value.
@ C9 insert after C8
+ A-PRM-1 MUST keep the size of each value when the two projects have different units.
@ C10 insert after C9
+ A-PRM-1 MUST write a value from the printer, the stock or a library part into the copied formulas as a plain value when the target does not have it, and name it before anything is added.
@ C11 insert after C10
+ A-PRM-1 MUST use the target's own parameter for a name that a copied formula uses and the set does not hold, and name it before anything is added.
@ C12 insert after C11
+ A-PRM-1 MUST refuse to add a set when a formula of the target would lose its value or go round in a circle by it, and change nothing.
@ C13 insert after C12
+ A-PRM-1 MUST refuse to copy parameters as one set when the same name stands for two different ones in it.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Other units
+verifies: [C9]
+---
+
+Framework: GoogleTest.
+
+**Given** a project in inches with slot = 3, slip = 0.5 and half = slot / 2 + slip.
+
+**When** slot and half are copied and pasted in a project in mm.
+
+**Then** slot is 76.2 mm, slip comes along with 12.7 mm, and half is 50.8 mm.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Names of the target and of the printer
+verifies: [C8, C10, C11]
+---
+
+Framework: GoogleTest.
+
+**Given** a set with inner = grid - 2 * wall, whose wall is not in the set; a set with fit_w = 20 + printer.slip, copied with slip 0.2.
+
+**When** the first is pasted in a project with Wall = 2; the second in one without a printer, and in one whose printer has slip 0.3.
+
+**Then** inner uses Wall; fit_w is 20.2 and 20.3; the list named Wall and the value that was written out.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: Theirs would break something
+verifies: [C12]
+---
+
+Framework: GoogleTest.
+
+**Given** a set with b = a * 2, and a target with b = 5 and a = b + 1.
+
+**When** it is pasted with Use theirs.
+
+**Then** it is refused, and the target is unchanged.
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: One name, two parameters
+verifies: [C13]
+---
+
+Framework: GoogleTest.
+
+**Given** wall in the project and another wall in the part Back, and rib = wall * 2 in Back.
+
+**When** both walls are copied; the project's wall and rib are copied; the wall of Back and rib are copied.
+
+**Then** the first two are refused and say to copy one after the other; the third arrives in the project of another file, with rib twice its wall.
--- a/prose.md
+++ b/prose.md
@@ -3,2 +3,4 @@
 Before anything is added, a list shows what will come. If a name exists already with another value, choose Keep mine (preselected), Use theirs, or Add as a new name. If a formula in the set uses something that is in neither place, that is added as a plain value, and the list says so. Pasting is one undo step.
+
+A set always arrives in the project's own scope, also when it was copied from a part. Use theirs changes only the value: the parameter keeps its place, its group and everything that uses it. A formula that uses a name the target has, and the set does not bring, uses the target's, and the list says so. A value from a printer or a stock that the target does not have is written into the formula as a number. Lengths stay the same length between a project in mm and one in inches.
 
@@ -14 +16,5 @@
 - TC-4 (GoogleTest): Something else on the clipboard.
+- TC-5 (GoogleTest): Other units.
+- TC-6 (GoogleTest): Names of the target and of the printer.
+- TC-7 (GoogleTest): Theirs would break something.
+- TC-8 (GoogleTest): One name, two parameters.
```
