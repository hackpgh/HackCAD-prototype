---
id: DLG-ELEC-03.CR-2
target: DLG-ELEC-03
kind: revision
version: pending
date: 2027-01-01
issue: "#122"
summary: "As built (#122): openings with their sizes, warm parts named, the lid's step, and a text on what is not checked"
pins: [definition@0.12.4]
from: af6fbed7f55c
to: a25220922912
---

## Clauses

@ E1 edit
~ Board | the [-board,-]{+board+} [-linked-]{+drawn+} [-board,-]{+in the project, module,+} reference board or mounting plate picked | "Pick a board or a mounting plate"
@ E2 edit
~ Wall | [-from-]{+checked against+} the printer profile | 2 mm by default
@ E4 replace
- Standoffs | "Screw into plastic", "Heat-set insert", and the screw size | default from the printer profile; height 5 mm
+ Standoffs | "Heat-set insert", "Screw into plastic", the screw size, and the height | inserts and "Largest that fits" by default; height 5 mm, and more when parts below the board need it; the screws used are named
@ E6 edit
~ Fan | "None", "30 mm", "40 mm" on the lid | adds the grille and four screw [-holes-]{+holes; a fan the lid is too small for is refused+}
@ E7 edit
~ Openings | one row per [-port-]{+port,+} [-that-]{+with+} [-meets-]{+the+} [-a-]{+size+} [-wall-]{+of its opening+} | ticked by [-default;-]{+default when the port meets a wall;+} a row can be unticked; [-hovering-]{+the+} [-highlights-]{+openings show in+} the [-opening-]{+preview; a port that reaches into the wall, or whose height is not known, says so+}
@ E8 edit
~ Finger notch | [-per-]{+a row under the+} opening [-|-]{+of+} [-offered on-]{+a+} card [-sockets-]{+socket | off until ticked+}
@ E9 edit
~ Vents |{+ "Over+} parts that get [-warm-]{+warm", with the parts named below+} | ticked by [-default-]{+default;+} [-over-]{+not+} [-motor-]{+offered+} [-drivers-]{+when no part is marked as warm+}
@ E11 insert after E10
+ The case | outside and inside size, and what is not checked | the text says that the case fits the sizes HackCAD has for the board and that the member measures the board and the plugs; parts whose height is not known are named
@ S2 edit
~ state no holes: the board has no mounting holes → "This board has no mounting holes. It will rest on corner supports."{+ and "They carry it, and nothing holds it down."+}
@ I2 edit
~ exit: OK adds "Enclosure base" and "Enclosure lid" with the print [-chip,-]{+chip;+} [-and-]{+the+} [-one-]{+lid's+} [-Enclosure-]{+own+} [-feature-]{+step+} [-in-]{+opens+} [-History-]{+the same settings+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -23,3 +23,3 @@
   VBoxLayout(spacing: 7) {
-    Label("Enclosure from board").bold()
+    Label("Enclosure").bold()
     HBoxLayout(spacing: 6) { Label("Board:"); ComboBox(items: ["Controller board"], currentText: "Controller board").id("E1"); Callout(1) }
@@ -31,3 +31,4 @@
       ComboBox(items: ["Screw into plastic", "Heat-set insert"], currentText: "Heat-set insert")
-      HBoxLayout(spacing: 6) { Label("Screw:"); ComboBox(items: ["M2.5", "M3"], currentText: "M3"); Label("Height:"); LineEdit("5 mm").frame(width: 60) }
+      HBoxLayout(spacing: 6) { Label("Screw:"); ComboBox(items: ["Largest that fits", "M2.5", "M3"], currentText: "Largest that fits") }
+      HBoxLayout(spacing: 6) { Label("Height:"); LineEdit("5 mm") }
     }
@@ -40,11 +41,12 @@
     VBoxLayout(spacing: 7) {
-      CheckBox("USB", checked: true)
-      CheckBox("Power", checked: true)
-      CheckBox("microSD", checked: true)
+      CheckBox("USB · 10 mm × 5.2 mm", checked: true)
+      CheckBox("Power · 11 mm × 13 mm", checked: true)
+      CheckBox("microSD · 14 mm × 3.8 mm", checked: true)
     }
     .id("E7")
-    HBoxLayout(spacing: 6) { Label("      "); CheckBox("Finger notch", checked: true).id("E8"); Callout(8); Spacer() }
+    HBoxLayout(spacing: 6) { Label("      "); CheckBox("Finger notch · microSD", checked: true).id("E8"); Callout(8); Spacer() }
     Separator()
     HBoxLayout(spacing: 6) { Label("Vents").bold(); Callout(9) }
-    VBoxLayout(spacing: 6) { CheckBox("Motor drivers (3)", checked: true) }.id("E9")
+    VBoxLayout(spacing: 6) { CheckBox("Over parts that get warm", checked: true); Label("Motor driver (3)") }.id("E9")
+    HBoxLayout(spacing: 6) { VBoxLayout(spacing: 6) { Label("Outside 106 mm × 76 mm × 27.6 mm,"); Label("inside 23.6 mm high."); Label("The case fits the sizes that HackCAD"); Label("has for the board. Measure your own"); Label("board and plugs before you print.") }.id("E11"); Callout(11) }
     Spacer()
```
