---
id: R-SKT-046.CR-2
target: R-SKT-046
kind: correction
version: 0.12.7
date: 2026-12-18
issue: "#232"
summary: "as built (#232): audit: A-BLD-1 P7 K6 the kernel's inline functions are hidden (#30); R-SKT-046 C9 TC-6 the count and the filter's words shorten (#228)"
from: ca2eccf0514d
to: ce7a4e63f2ba
---

## Clauses

@ C9 insert after C8
+ A-UI-1 MUST show the count of C6 as "N hidden" when the hint bar has no room for its words beside its other parts at their smallest, and only after that MUST give the three buttons of the mark filter the words All, Dimensions and None, a button's tooltip then starting with its full words and its accessible name staying its full words.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: The count shortens first, then the filter's words
+verifies: [C9]
+---
+
+Framework: Qt Test (viewport_marks_zoom_test, theCountShortensFirst).
+
+**Given** a busy sketch with more than one mark hidden, drawn in a window that is narrowed step by step, at 100 % and at 200 % interface scale.
+
+**When** the window narrows until the hint bar has no room for its parts.
+
+**Then** the count reads "N hidden" before the buttons of the mark filter say All, Dimensions and None; the buttons never become narrower than the words they show; a compact button's tooltip starts with its full words and its accessible name is its full words.
--- a/prose.md
+++ b/prose.md
@@ -13 +13,2 @@
 - TC-5 (Qt Test): The count, and nothing changes in the sketch.
+- TC-6 (Qt Test): The count shortens first, then the filter's words.
```
