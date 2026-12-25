---
id: SCR-SKETCH-02.CR-6
target: SCR-SKETCH-02
kind: revision
version: pending
date: 2026-12-24
issue: "#62"
summary: "as built (#62): the References section, dragging a card onto the canvas, refused and lost references"
pins: [definition@0.11.2]
from: 1f38b099a960
to: 9e25a1348a04
---

## Clauses

@ meta.serves
- [F-SKT-3, F-APP-6 (E7 I3), F-SKT-2 (E8 S5 S6 I4)]
+ [F-SKT-3, F-APP-6 (E7 I3), F-SKT-2 (E8 S5 S6 I4), F-SKT-10 (E9 S7 I5 I6)]
@ meta.satisfies
- [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8, F-APP-6.AC3, F-SKT-2.AC8]
+ [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8, F-APP-6.AC3, F-SKT-2.AC8, F-SKT-10.AC4, F-SKT-10.AC5]
@ E9 insert after E8
+ References section | the heading "References" and a row for each sketch shown as a reference in the open one: its name, a Hide or Show button and a "⋯" button | above E1, below E8; only while the open sketch shows a reference; "⋯" opens the menu of I5
@ S7 insert after S6
+ state source lost: the sketch that a reference shows was deleted → its row in E9 reads "Case openings · source lost", its lines stay as they were last seen, still violet and dashed, and of its menu Move, Turn and Mirror are grey
@ I5 insert after I4
+ "⋯" in E9, or a right-click on a line of the reference in the canvas, opens Copy into sketch, Move reference, Turn reference 90°, Mirror reference, Hide reference (or Show reference) and Remove reference; with some of its lines selected in the canvas also Copy the selected lines into sketch; each is one undo step
@ I6 insert after I5
+ Move reference lets the pointer carry the reference by its point nearest to the click; it snaps to points of the sketch's own shapes and to the origin; R turns it by 90°, M mirrors it, a click or Enter places it and Esc leaves it where it was; the hint row reads "Click where the reference goes · R turns it, M mirrors it · Esc leaves it where it was"
@ A1 edit
~ rows are a list with the sentence as the accessible name, and "fights another rule" after it in a conflict; the eye reads "Hide mark" or "Show mark" and the bin "Remove rule"; the arrow keys move through the list, Enter chooses a row and Delete removes its [-rule-]{+rule; in E9 the buttons read "Hide reference Case openings", "Show reference Case openings" and "More for reference Case openings"+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -28,2 +28,7 @@
   .padding(5).background(.surface).border(.separator).cornerRadius(3).id("E8")
+  VStack(alignment: .leading, spacing: 5) {
+    HStack(spacing: 6) { Text("References").bold(); Callout(9) }
+    HStack(spacing: 4) { Text("Case openings").font(.caption); Spacer(); PushButton("Hide").frame(width: 50); PushButton("⋯").frame(width: 30) }
+  }
+  .padding(5).background(.surface).border(.separator).cornerRadius(3).id("E9")
   HStack(spacing: 6) { Label("Constraints (10)").bold().id("E1"); Callout(1) }
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 **Name and shape sections (SRC-41).** Testers looked for the sketch's name in its properties, beside its rules, so the panel now starts with a Name field. A polygon also keeps its number of sides and width there: selecting it shows a small Polygon section, so a count typed wrong while drawing is fixed without drawing again.
+
+**References.** A sketch shown as a reference is not one of the open sketch's own shapes, so it has no group among the rules. It is listed above them by name, because a hidden reference has nothing left in the canvas to click, and a reference whose source was deleted has to say so somewhere.
```
