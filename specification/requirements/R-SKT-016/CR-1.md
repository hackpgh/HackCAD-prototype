---
id: R-SKT-016.CR-1
target: R-SKT-016
kind: correction
version: 0.10.4
date: 2026-12-15
issue: "#17"
summary: "as built (#17): Constrain works, the filter keeps the marks of a conflict, the hint bar names the rules that fight, and the words of the list and the picker"
from: 059ca5793bb4
to: a2045116b87b
---

## Clauses

@ C7 insert after C6
+ A-UI-1 MUST name in the hint bar the constraints of a conflict, and ask to remove one of them, while no tool is active and nothing is selected.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -10,3 +10,3 @@
 
-**When** its width and height are typed, and Lock position is applied.
+**When** its width and height are typed, and the whole sketch is locked with Shift+K.
 
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: The hint names the rules that fight
+verifies: [C7]
+---
+
+Framework: Qt Test.
+
+**Given** a saved rectangle whose bottom edge has two lengths, 40 mm and 55 mm.
+
+**When** its sketch is opened.
+
+**Then** the hint bar reads "Remove one of the rules in red, they fight:" and then both sentences.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Lines that can still move are blue with open handles. Lines that cannot are black (white on a dark background) with solid handles. Items in a clash are red with a warning triangle. Geometry projected from other parts is drawn in dashed blue with a link mark, and construction lines in thin dashes. The picture changes as soon as the sketch is solved.
+**Requirement.** Lines that can still move are blue with open handles. Lines that cannot are black (white on a dark background) with solid handles. Items in a clash are red with a warning triangle. Geometry projected from other parts is drawn in dashed blue with a link mark, and construction lines in thin dashes. The picture changes as soon as the sketch is solved. While rules clash, the hint bar names them and asks to remove one.
 
@@ -12,2 +12,3 @@
 - TC-4 (GoogleTest): Contrast in every theme.
+- TC-5 (Qt Test): The hint names the rules that fight.
 - TC-M1 (manual): Readable without colour.
```
