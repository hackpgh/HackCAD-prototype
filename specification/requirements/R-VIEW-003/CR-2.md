---
id: R-VIEW-003.CR-2
target: R-VIEW-003
kind: revision
version: 0.18.0
date: 2026-12-19
issue: "#269"
summary: "SRC-41 (#269): rename in place and in Properties (R-APP-028, R-APP-029, R-SKT-038 C6 TC-2); polygon keeps sides and width (R-SKT-052); fields that say they take typing (R-SKT-053); drag orbits, Option+drag pans, sideways two-finger drag and wheel pan, hint (R-VIEW-002 C3 C10 C12 C13 C16-C18, TC-2 TC-5 TC-6 TC-8 TC-9); Shift+drag box, provisional (R-VIEW-003 C6 TC-3, R-SKT-047 C8 TC-9)"
from: 06113c884a50
to: f51b5158d55a
---

## Clauses

@ meta.source
- [F-VIEW-1.AC2, F-VIEW-1.C3, SRC-16#p5, SRC-16#p6, SRC-16#p8]
+ [SRC-41, F-VIEW-1.AC16, F-VIEW-1.AC2, F-VIEW-1.C3, SRC-16#p5, SRC-16#p6, SRC-16#p8]
@ C6 edit
~ A-UI-1 MUST [-select-]{+draw a selection box+} with a {+left +}drag{+ while Shift is held, and select, replacing the selection, with a box drawn+} from left to right the bodies entirely inside [-the box,-]{+it,+} and{+ with one drawn+} from right to left also those it crosses.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -9,3 +9,3 @@
 **Given** two boxes side by side in front view.
-**When** a box is dragged around the left one and half of the right one, first left to right and then right to left; then the left body is clicked in the tree.
-**Then** the selection is the left body; then both; and the click in the tree lights the same body in the viewport and in the Assembly workspace.
+**When** a box is dragged with Shift held around the left one and half of the right one, first left to right and then right to left; then the same drag is made without Shift; then the left body is clicked in the tree.
+**Then** the selection is the left body; then both; the drag without Shift draws no box, orbits and leaves both selected; and the click in the tree lights the same body in the viewport and in the Assembly workspace.
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** Qt Test with simulated pointer moves.
+
+**The box moves to Shift + drag (SRC-41).** A plain left drag now orbits (R-VIEW-002.C16), so the selection box is drawn with Shift held. It replaces the selection, as the plain box did, rather than adding to it; a selected sketch is kept by a box that holds no part (R-SKT-047.C8). The developer chose to try this gesture and decide further with testers' feedback.
```
