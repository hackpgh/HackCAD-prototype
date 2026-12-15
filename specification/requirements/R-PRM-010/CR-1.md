---
id: R-PRM-010.CR-1
target: R-PRM-010
kind: correction
version: 0.9.1
date: 2026-12-15
issue: "#23"
summary: "as built (#23): scopes, outside values and sets of parameters, with the panel and the paste window"
from: a04a0be87514
to: ea6782bf7c04
---

## Clauses

@ C9 insert after C8
+ A-DOC-1 MUST keep a copy of the values of the chosen printer, and of the stock of each part, in the project.
@ C10 insert after C9
+ A-PRM-1 MUST write a part's new name into the formulas that use its settings when the part is renamed.
@ C11 insert after C10
+ A-PRM-1 MUST refuse an exposed setting that a formula could not name, because the part's name has a space or such, or another part of the same name has that setting.
@ C12 insert after C11
+ A-PRM-1 MUST refuse to delete a part when a formula outside it uses one of its settings, and name the formula.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: The values are kept in the project
+verifies: [C6, C9]
+---
+
+Framework: GoogleTest.
+
+**Given** fit_w = 20 + printer.slip with P1 chosen and then removed, and a part with a stock.
+
+**When** the project is saved and opened again.
+
+**Then** the stock has the same values, and fit_w still has the error "No printer is chosen" and keeps 20.2.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: Names of parts with settings
+verifies: [C10, C11, C12]
+---
+
+Framework: GoogleTest.
+
+**Given** the part Back with the setting length, and half = Back.length / 2.
+
+**When** Back is deleted; then Back is renamed to rail, and then to "My rail"; a second part rail gets a setting length; a part "My shelf" gets a setting.
+
+**Then** the deletion is refused and names half; half is rail.length / 2; the other names and settings are refused with the reason.
--- a/prose.md
+++ b/prose.md
@@ -5,2 +5,6 @@
 The settings of a library part, such as rail.length, are the other way round: they can be used under the part's name and can be set from a project formula.
+
+The project keeps a copy of the values of its printer and stock, so that it opens with the same sizes on a computer that does not have that profile. Choosing another printer or stock can be undone.
+
+HackCAD brings no values of its own. Until the printer profiles (issue 48) and the stock libraries (issues 73 and 84) exist, nothing in the app chooses a printer or a stock: the commands set_printer and set_stock are there for them, and the tests supply made-up profiles. Until then the panel shows no Printer or Material heading, and the link of C7 is disabled and says that it comes later.
 
@@ -15 +19,3 @@
 - TC-5 (Qt Test): The locked rows.
+- TC-6 (GoogleTest): The values are kept in the project.
+- TC-7 (GoogleTest): Names of parts with settings.
```
