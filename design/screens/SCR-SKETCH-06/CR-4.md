---
id: SCR-SKETCH-06.CR-4
target: SCR-SKETCH-06
kind: revision
version: pending
date: 2026-12-24
issue: "#62"
summary: "as built (#62): the References section, dragging a card onto the canvas, refused and lost references"
pins: [definition@0.11.2]
from: 6214a7eea4fe
to: eaade12ed686
---

## Clauses

@ E4 replace
- Choices with a sketch open | Add to this sketch, Show as reference | on the selected card
+ Choices with a sketch open | Add to this sketch, Show as reference | under the list, for the selected card, while a sketch is open; not for the open sketch itself; hovering one shows in the canvas what it would do; a choice that cannot be made is grey with the reason as its hover text (S5)
@ S5 insert after S4
+ state reference refused: the selected sketch is built from the open one, or shows it as a reference already and that has not been moved → Show as reference is grey with the reason, such as "Case openings is built from this sketch"; Add to this sketch stays
@ I5 insert after I3
+ dragging a card onto the canvas of an open sketch opens DLG-SKETCH-05 at the drop point; the open sketch's own card, and any card while no sketch is open, is not accepted there

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -36,5 +36,4 @@
     OtherState(caption: "The selected card with a sketch open", width: 250) {
-      SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times", selected: true) {
-        HStack(spacing: 4) { VStack(spacing: 4) { PushButton("Add to this sketch").frame(width: 130); PushButton("Show as reference").frame(width: 130) }.id("E4"); Callout(4); Spacer() }
-      }
+      SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times", selected: true)
+      HStack(spacing: 4) { VStack(spacing: 4) { PushButton("Add to this sketch").frame(width: 130); PushButton("Show as reference").frame(width: 130) }.id("E4"); Callout(4); Spacer() }
     }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 A picture list of every sketch in the project, and the starting point for using one again.
+
+With a sketch open, the tab is where another sketch is brought in: with the two buttons under the list, or by dragging its card onto the canvas. The buttons stand under the list, like the ones for a sketch that is not open, because the cards are rows of a list. They are themselves the question that the chooser asks, so choosing one there asks nothing more.
```
