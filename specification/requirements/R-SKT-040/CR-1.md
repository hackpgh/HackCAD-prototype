---
id: R-SKT-040.CR-1
target: R-SKT-040
kind: revision
version: pending
date: 2026-12-24
issue: "#62"
summary: "as built (#62): the References section, dragging a card onto the canvas, refused and lost references"
from: e35088de5039
to: a5ced2770ccf
---

## Clauses

@ meta.design
- [SCR-SKETCH-06.E4, DLG-SKETCH-05, FL-SKETCH-03, UXR-SKETCH-003.C3]
+ [SCR-SKETCH-06.E4, SCR-SKETCH-06.S5, SCR-SKETCH-06.I5, DLG-SKETCH-05, FL-SKETCH-03, UXR-SKETCH-003.C3]
@ C7 insert after C6
+ A-UI-1 MUST disable Show as reference, with the reason, for a sketch that cannot be shown as one, and keep Add to this sketch.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: Shown already
+verifies: [C7]
+---
+
+Framework: Qt Test.
+
+**Given** an open sketch, and "Case openings" shown in it as a reference that has not been moved.
+
+**When** the card of "Case openings" is selected.
+
+**Then** Show as reference is disabled and its hover text gives the reason; Add to this sketch is enabled and adds the lines.
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,6 @@
 Hovering a choice previews it in place. Neither is marked as the usual one. Esc, or a click elsewhere, adds nothing.
+
+**As built.** The two choices stand under the list of cards, for the selected one, and in the chooser that a dropped card opens at the pointer. Both preview while hovered, and a choice that cannot be made is grey and says why. The sketch comes in where it lies in the project, seen square to the open sketch, and not at the drop point. Dropping a card while no sketch is open does nothing.
+
+The copy is merged: its formulas are kept, edges that were projected from other parts become lines locked where they are, and references that the source itself shows are left out. A click beside the chooser closes it and does nothing else.
 
@@ -14 +18,2 @@
 - TC-3 (Qt Test): From the card.
+- TC-4 (Qt Test): Shown already.
```
