---
id: R-SKT-038.CR-1
target: R-SKT-038
kind: revision
version: 0.18.0
date: 2026-12-19
issue: "#269"
summary: "SRC-41 (#269): rename in place and in Properties (R-APP-028, R-APP-029, R-SKT-038 C6 TC-2); polygon keeps sides and width (R-SKT-052); fields that say they take typing (R-SKT-053); drag orbits, Option+drag pans, sideways two-finger drag and wheel pan, hint (R-VIEW-002 C3 C10 C12 C13 C16-C18, TC-2 TC-5 TC-6 TC-8 TC-9); Shift+drag box, provisional (R-VIEW-003 C6 TC-3, R-SKT-047 C8 TC-9)"
from: 9c50f61f1c49
to: 47663ff2529b
---

## Clauses

@ meta.source
- [F-SKT-10.C1, F-SKT-10.AC1]
+ [SRC-41, F-APP-6.AC6, F-SKT-10.C1, F-SKT-10.AC1]
@ meta.design
- [SCR-SKETCH-06.E1, SCR-SKETCH-06.E2, SCR-SKETCH-06.E3, SCR-SKETCH-06.S1, SCR-SKETCH-06.S2, SCR-SKETCH-06.I2]
+ [SCR-SKETCH-06.E1, SCR-SKETCH-06.E2, SCR-SKETCH-06.E3, SCR-SKETCH-06.S1, SCR-SKETCH-06.S2, SCR-SKETCH-06.I2, SCR-SKETCH-06.I4]
@ C6 edit
~ A-UI-1 MUST open a sketch for editing on {+Enter on its card and on Edit sketch in its right-click menu, and rename it on +}a double-click of its [-card.-]{+name as R-APP-028 says.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -2,12 +2,12 @@
 id: TC-2
-title: Filters combine
-verifies: [C3, C4]
+title: Open with Enter, rename with a double-click
+verifies: [C6]
 ---
 
-Framework: Qt Test.
+Qt Test, shell.
 
-**Given** the same project with the tag "openings" on one case sketch and one board sketch.
+**Given** a project with Sketch 1 and Sketch 2, the Sketches tab shown, no sketch open.
 
-**When** the part Case is chosen, then the tag "openings" as well, then Not used as well.
+**When** Sketch 1's name is double-clicked and Esc pressed; then Enter is pressed on Sketch 1's card and the sketch finished; then Edit sketch is chosen in Sketch 2's right-click menu.
 
-**Then** three cards remain, then one, then none, with "No sketch matches" and Clear filters.
+**Then** the double-click puts a name field over the name and opens no sketch; Enter opens Sketch 1 for editing; Edit sketch opens Sketch 2.
```
