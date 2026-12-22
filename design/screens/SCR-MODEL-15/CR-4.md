---
id: SCR-MODEL-15.CR-4
target: SCR-MODEL-15
kind: revision
version: pending
date: 2026-12-22
issue: "#137"
summary: "as built (#137): the diffuser is built (E4 with the edge named by the click and Translucent white, S4 red ghost, I1 four kinds); the Lip tool offers Two bodies you click; the groove of a lip between two bodies has the gap on both sides (C5)"
pins: [definition@0.11.2]
from: 36d42e7a92b3
to: 2b3d55c32859
---

## Clauses

@ E4 replace
- Diffuser | Opening edge, Thickness, Inset, Material | makes a new translucent body; not built yet.
+ Diffuser | Opening edge (named by the click, with a cross to clear it), Thickness, Inset, Material ("Translucent white" or a name typed in) | makes a new translucent body, named Diffuser, in the opening; until an edge is clicked the hint bar says "Click an edge round the opening to fill".
@ E5 edit
~ Why line | one sentence under each {+value +}suggested [-value-]{+by the printer profile+} | "0.4 mm: print-in-place gap for this printer".
@ S4 edit
~ opening not closed:{+ red ghost,+} "Pick the edge of a closed [-opening"; not built yet, with the diffuser.-]{+opening".+}
@ I1 edit
~ entry: one Print features tool on the 3D-print toolbar; its Make choice picks Snap fit, Living [-hinge-]{+hinge, Spring+} or [-Spring.-]{+Diffuser; started with an edge selected and no body, it is on Diffuser with that edge.+}
@ I3 edit
~ Add on each of the [-three-]{+four+} makes one Undo step; the clearance is filled in from the printer profile, and the row names the profile it came from; a hinge strip thinner than the nozzle width is refused (S2).

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -81,6 +81,6 @@
       FormLayout {
-        FormRow("Opening edge:") { LineEdit("Oval opening", clearButtonEnabled: true) }
-        FormRow("Thickness:") { LineEdit("=window_t") }
+        FormRow("Opening edge:") { LineEdit("Edge of Front shell", clearButtonEnabled: true) }
+        FormRow("Thickness:") { LineEdit("1.2 mm") }
         FormRow("Inset:") { LineEdit("0.2 mm") }
-        FormRow("Material:") { ComboBox(items: ["PETG translucent"], currentText: "PETG translucent") }
+        FormRow("Material:") { ComboBox(items: ["Translucent white"], currentText: "Translucent white") }
       }
--- a/prose.md
+++ b/prose.md
@@ -2,5 +2,7 @@
 
-As built (#136): one Print features tool on the 3D-print toolbar holds the three kinds that are built (snap fit, living
-hinge, spring) behind a Make choice; the diffuser (E4, S4) and dragging hooks or a spring in the viewport (I2) are not
-built yet. A living hinge whose gap is less than 3.2 times its thickness fails with "The gap must be at least … mm for the
-hinge to fold shut."
+As built (#136, #137): one Print features tool on the 3D-print toolbar holds the four kinds (snap fit, living hinge,
+spring, diffuser) behind a Make choice; dragging hooks or a spring in the viewport (I2) is not built yet. The diffuser
+picks one edge, not bodies: its row names the body the edge is on ("Edge of Front shell"), its sizes come from R-FEAT-033
+rather than the printer, so it has no Clearance row and no why line, and its Material is an editable list whose only
+item is "Translucent white". A living hinge whose gap is less than 3.2 times its thickness fails with "The gap must be
+at least … mm for the hinge to fold shut."
```
