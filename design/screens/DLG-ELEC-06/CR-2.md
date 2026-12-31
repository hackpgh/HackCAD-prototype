---
id: DLG-ELEC-06.CR-2
target: DLG-ELEC-06
kind: correction
version: pending
date: 2026-12-30
issue: 121
summary: "Mounting plate as built: modules are ticked in a list, the size is fitted or typed, standoffs start at 5 mm, Insert as is in the insert panel of the library (#121)"
pins: [definition@0.12.4]
from: 9b1ac5dfa929
to: 330cc9b9f798
---

## Clauses

@ E1 edit
~ Modules | the modules [-selected or -]on the surface{+ that stand on nothing else yet, all ticked+} | a list with their hole [-counts-]{+counts; a module without a tick is left off the plate+}
@ E2 edit
~ Plate | size and thickness | "Fit to modules" by default, {+or "Type the size" with a length and a width; +}3 mm thick
@ E3 edit
~ Standoffs | "Heat-set insert", "Screw into plastic", and [-height-]{+height, 5 mm to start+} |{+ the number of standoffs with the thread, such as+} "16 standoffs · M2.5 heat-set inserts"
@ E5 edit
~ Preview | plate, standoffs and modules | modules that were moved show a ghost at the old [-place-]{+place, with a line to the new one+}
@ E6 edit
~ Insert as | "Part", "Part + standoffs", "Reference" | [-shown-]{+in+} [-instead-]{+the insert panel+} of [-E1-]{+the+} [-to-]{+library,+} [-E4-]{+not here,+} when a[- single-] module is dropped on a {+flat face of a +}body
@ S1 edit
~ state no modules: → OK is disabled, and the {+panel and the +}hint bar [-reads-]{+read+} "Drag modules from the Electronics shelf first."
@ S3 edit
~ state typed plate too small: → "The modules need at least 74 × 66 [-mm."-]{+mm.", with the size in the units of the project; OK is disabled+}
@ I2 edit
~ exit: OK adds "Mounting plate" with the print chip; the standoffs follow when a module is {+moved. Modules that are +}moved{+ too close afterwards are pushed apart the next time the plate is edited+}
@ A1 edit
~ [-modules-]{+the module that is chosen in the list or the view+} can be moved with the arrow keys in 1 mm steps

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -27,3 +27,3 @@
     HBoxLayout(spacing: 6) { Label("Modules"); Callout(1) }
-    TableView(columns: ["Module", "Holes"], rows: [["ESP32 DevKit", "4"], ["TMC2209 driver", "4"], ["TMC2209 driver", "4"], ["Buck 12 V to 5 V", "4"]], selection: [2], rowHeaders: false).id("E1")
+    VBoxLayout(spacing: 5) { CheckBox("Relay module · 4 holes", checked: true); CheckBox("FluidNC controller · 4 holes", checked: true); CheckBox("L298N driver · 4 holes", checked: true); CheckBox("DM542T driver · 4 holes", checked: true); CheckBox("TMC2209 driver · No holes: corner supports") }.id("E1")
     Separator()
@@ -31,3 +31,3 @@
     VBoxLayout(spacing: 6) {
-      ComboBox(items: ["Fit to modules"], currentText: "Fit to modules")
+      ComboBox(items: ["Fit to modules", "Type the size"], currentText: "Fit to modules")
       HBoxLayout(spacing: 6) { Label("Thickness:"); LineEdit("3 mm") }
@@ -39,3 +39,3 @@
       ComboBox(items: ["Heat-set insert", "Screw into plastic"], currentText: "Heat-set insert")
-      HBoxLayout(spacing: 6) { Label("Height:"); LineEdit("6 mm") }
+      HBoxLayout(spacing: 6) { Label("Height:"); LineEdit("5 mm") }
       Text("16 standoffs · M2.5 heat-set inserts").foregroundStyle(.secondary)
@@ -54,3 +54,3 @@
 } states: {
-  OtherState(when: "The panel when one module is dropped on a body", width: 330) {
+  OtherState(when: "In the insert panel of the library, when a module is dropped on a body", width: 330) {
     Label("Insert as").bold()
```
