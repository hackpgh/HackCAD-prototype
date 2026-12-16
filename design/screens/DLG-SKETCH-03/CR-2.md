---
id: DLG-SKETCH-03.CR-2
target: DLG-SKETCH-03
kind: revision
version: 0.8.4
date: 2026-12-16
issue: "#19"
summary: "as built (#19): the conflict card; several rules go together where no single one settles a clash, the other ways are in a menu of their own button, and the wording of the sentences and notes"
pins: [definition@0.4.3]
from: d2ce7c3782d8
to: f53cd3d2ab79
---

## Clauses

@ E3 edit
~ Keep new button | "Keep 50 · removes: right half is 30" | names every rule it would [-remove-]{+remove; for a rule without a size "Keep the new rule · removes: ‹rules›"+}
@ E4 replace
- Keep old button | "Keep 60" | discards the new rule
+ Keep old button | "Keep 60" | discards the new rule; has the focus when the card opens, so that Enter changes nothing; "Keep the drawing as it is" for a rule without a size
@ E6 insert after E5
+ Another rule button | "Remove another rule instead" | opens a menu of the other ways to make room; shown when there are any
@ S2 edit
~ state several ways out: more than one old rule could go → Keep new [-offers a menu of-]{+proposes+} the [-single-]{+most+} [-rules-]{+recent rule+} whose removal settles it, {+and the menu of E6 has the others, +}the most recent [-first-]{+first; pointing at one previews it+}
@ I2 replace
- Esc is the same as Keep old
+ Esc is the same as Keep old; a click in the canvas and Delete do nothing while the card is open, and turning, moving and zooming the view still work

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -17,2 +17,3 @@
       HStack(spacing: 6) { PushButton("Keep 50 · removes: right half is 30").frame(maxWidth: .infinity).id("E3"); Callout(3) }
+      HStack(spacing: 6) { PushButton("Remove another rule instead ▾").frame(maxWidth: .infinity).id("E6"); Callout(6) }
       HStack(spacing: 6) { PushButton("Keep 60").frame(maxWidth: .infinity).id("E4"); Callout(4) }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The card is a small panel beside the red items, not a window in the middle of the screen. The member can still turn, zoom and read the sketch before choosing.
+
+It keeps clear of the red items and of the buttons over the canvas as far as there is room, follows them when the view moves, and stays inside the canvas. The rule in question stands in red in the rule list, without an eye or a bin, and is not counted.
```
