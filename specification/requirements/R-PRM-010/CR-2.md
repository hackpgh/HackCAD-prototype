---
id: R-PRM-010.CR-2
target: R-PRM-010
kind: revision
version: pending
date: 2026-12-26
issue: "#73"
summary: "as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel"
from: ea6782bf7c04
to: 0c6dc18ed711
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: The way to a stock
+verifies: [C7]
+---
+
+Framework: Qt Test.
+
+**Given** a project with birch plywood 3/4 in as project stock.
+
+**When** the Parameters panel is opened and "From Plywood, 3/4 in (birch)" is clicked in the row stock.thickness.
+
+**Then** the Parameters panel closes and the properties show that stock.
--- a/prose.md
+++ b/prose.md
@@ -8,3 +8,3 @@
 
-HackCAD brings no values of its own. Until the printer profiles (issue 48) and the stock libraries (issues 73 and 84) exist, nothing in the app chooses a printer or a stock: the commands set_printer and set_stock are there for them, and the tests supply made-up profiles. Until then the panel shows no Printer or Material heading, and the link of C7 is disabled and says that it comes later.
+Stocks come from the stock library (R-WOOD-001) and are chosen as R-WOOD-002 says; the values of the project's stock stand below the heading Material, those of a part's own stock below that part, and the link of C7 opens the panel of the stock, or the milled size when that is what counts. The link to a printer profile is disabled and says that it comes later, as a profile has no place of its own in the window yet.
 
@@ -21 +21,2 @@
 - TC-7 (GoogleTest): Names of parts with settings.
+- TC-8 (Qt Test): The way to a stock.
```
