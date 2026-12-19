---
id: R-SKT-047.CR-8
target: R-SKT-047
kind: revision
version: 0.18.0
date: 2026-12-19
issue: "#269"
summary: "SRC-41 (#269): rename in place and in Properties (R-APP-028, R-APP-029, R-SKT-038 C6 TC-2); polygon keeps sides and width (R-SKT-052); fields that say they take typing (R-SKT-053); drag orbits, Option+drag pans, sideways two-finger drag and wheel pan, hint (R-VIEW-002 C3 C10 C12 C13 C16-C18, TC-2 TC-5 TC-6 TC-8 TC-9); Shift+drag box, provisional (R-VIEW-003 C6 TC-3, R-SKT-047 C8 TC-9)"
from: 2459839e6636
to: 5deac4cbe396
---

## Clauses

@ C8 edit
~ A-UI-1 MUST keep a selected sketch selected and drawn in place on a click, plain or with Shift, where no part of a body is under the pointer (on empty space or on the drawing of C10), and on a box drag {+(Shift + drag, R-VIEW-003.C6) +}that encloses or crosses no part of a body, wherever the box lies, and stop drawing it only when it leaves the selection: on Esc, on another selection, on Shift+click on its drawing or in the lists, or when it is opened.

## Files

```diff
--- a/TC-9.md
+++ b/TC-9.md
@@ -10,3 +10,3 @@
 
-**When** a box is dragged within Sketch 2's label, then on empty space from right to left, then on empty space from left to right; then a box is dragged over the whole view; then, with no sketch selected, a box is dragged on empty space.
+**When** a box is dragged with Shift held (R-VIEW-003.C6) within Sketch 2's label, then on empty space from right to left, then on empty space from left to right; then a box is dragged over the whole view; then, with no sketch selected, a box is dragged on empty space.
 
```
