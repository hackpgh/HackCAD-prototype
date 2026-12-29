---
id: DLG-ELEC-01.CR-3
target: DLG-ELEC-01
kind: correction
version: pending
date: 2026-12-28
issue: "#119"
summary: "as built (#119): the kinds of proto board show under the cards; Full, Half and Mini are buttons; Continue becomes Add board; a bus-pattern board asks for its columns only"
pins: [definition@0.12.3]
from: a6af37d240c6
to: 4344b05bebfa
---

## Clauses

@ E2 edit
~ Continue | — | enabled once a card is picked; for the card of drawing it closes the dialog and opens the Board view on a millimetre grid with the outline tool [-active-]{+active; with Proto board picked the same button is E7+}
@ E4 edit
~ Proto board types | "Breadboard" [-(Full,-]{+("Full",+} [-Half,-]{+"Half",+} [-Mini),-]{+"Mini"),+} "Perfboard", "Stripboard", "Bus-pattern board" |{+ shown under the cards once Proto board is picked;+} each type shows a thumbnail of its holes and the line "5-hole rows, power rails", "Every pad is separate", "Copper strips", or "Rows and rails, [-soldered"-]{+soldered"; the three sizes are buttons on the row of the breadboard that say how many columns and holes they have, and one click on a size picks the breadboard too+}
@ E5 edit
~ Size fields | "Columns" and "Rows" in holes | {+both +}shown for [-Perfboard, Stripboard-]{+Perfboard+} and {+Stripboard, Columns alone for +}Bus-pattern [-board;-]{+board, which has ten rows and its rails as made;+} defaults 24 × 18
@ E7 edit
~ Add board | — |{+ takes the place of Continue while Proto board is picked and+} creates the proto board; the button is disabled until a type and a valid size are [-chosen-]{+chosen, and the line beside it says which is missing+}
@ I3 edit
~ exit: a proto board opens SCR-ELEC-01; Netlist [-(if the project has none yet) -]and "Breadboard layout"{+ ("Perfboard", "Stripboard" and "Bus-pattern board" for the others, with a number when there are several)+} appear in the model tree

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -30,3 +30,3 @@
       HBoxLayout(spacing: 8) {
-        HBoxLayout(spacing: 8) { Label("Columns:"); SpinBox(value: 24).frame(width: 70); Label("Rows:"); SpinBox(value: 18).frame(width: 70); Label("holes").foregroundStyle(.secondary) }.id("E5")
+        HBoxLayout(spacing: 8) { Label("Columns:"); SpinBox(value: 24).frame(width: 70); Label("Rows:"); SpinBox(value: 18).frame(width: 70) }.id("E5")
         Callout(5)
@@ -34,3 +34,3 @@
       }
-      HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Add board", default: true).id("E7"); Callout(7) }
+      HBoxLayout(spacing: 8) { Label("You place the parts next.").foregroundStyle(.secondary); Spacer(); PushButton("Cancel"); PushButton("Add board", default: true).id("E7"); Callout(7) }
     }
@@ -46,4 +46,4 @@
     }
-    OtherState(when: "Breadboard is picked", width: 130) {
-      ComboBox(items: ["Full", "Half", "Mini"], currentText: "Half")
+    OtherState(when: "Breadboard is picked", width: 230) {
+      HBoxLayout(spacing: 6) { PushButton("Full"); PushButton("Half", default: true); PushButton("Mini") }
     }
```
