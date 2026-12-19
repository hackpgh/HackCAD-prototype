---
id: R-SKT-038.CR-2
target: R-SKT-038
kind: correction
version: 0.18.0
date: 2026-12-19
issue: "#269"
summary: "SRC-41 (#269): keep TC-2 (filters), the rename test is TC-5; TC-4 opens with Enter"
from: 47663ff2529b
to: 045bc4eab622
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -2,12 +2,12 @@
 id: TC-2
-title: Open with Enter, rename with a double-click
-verifies: [C6]
+title: Filters combine
+verifies: [C3, C4]
 ---
 
-Qt Test, shell.
+Framework: Qt Test.
 
-**Given** a project with Sketch 1 and Sketch 2, the Sketches tab shown, no sketch open.
+**Given** the same project with the tag "openings" on one case sketch and one board sketch.
 
-**When** Sketch 1's name is double-clicked and Esc pressed; then Enter is pressed on Sketch 1's card and the sketch finished; then Edit sketch is chosen in Sketch 2's right-click menu.
+**When** the part Case is chosen, then the tag "openings" as well, then Not used as well.
 
-**Then** the double-click puts a name field over the name and opens no sketch; Enter opens Sketch 1 for editing; Edit sketch opens Sketch 2.
+**Then** three cards remain, then one, then none, with "No sketch matches" and Clear filters.
--- a/TC-4.md
+++ b/TC-4.md
@@ -10,3 +10,3 @@
 
-**When** a card is double-clicked; the new project's tab is opened.
+**When** Enter is pressed on a card; the new project's tab is opened.
 
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Open with Enter, rename with a double-click
+verifies: [C6]
+---
+
+Qt Test, shell.
+
+**Given** a project with Sketch 1 and Sketch 2, the Sketches tab shown, no sketch open.
+
+**When** Sketch 1's name is double-clicked and Esc pressed; then Enter is pressed on Sketch 1's card and the sketch finished; then Edit sketch is chosen in Sketch 2's right-click menu.
+
+**Then** the double-click puts a name field over the name and opens no sketch; Enter opens Sketch 1 for editing; Edit sketch opens Sketch 2.
```
