---
id: DLG-ELEC-02.CR-2
target: DLG-ELEC-02
kind: correction
version: pending
date: 2027-01-01
issue: "#129"
summary: "As built (#129): Promote and the jumper button sit in the strip of the view; the Promote dialog as it opens, with its refusals; the jumper panel, Make jumper beside a route that fails, a jumper placed by hand; two fields of the machine for jumper holes and pads"
pins: [definition@0.12.4]
from: f122f12af012
to: 439471d54712
---

## Clauses

@ E1 edit
~ Board size | "Fit to parts" and the stock blanks (70 × 50 mm, 100 × 70 mm, and the space's own) | Fit to parts is the [-default-]{+default; the blanks are sorted by size+}
@ E3 replace
- Machine and bit | the project's CNC and its isolation bits | below it, the resulting rules: "Traces 0.6 mm, gaps 0.4 mm"
+ Machine and bit | the CNCs of the space and its V-bits with a known tip width | the machine that is marked for circuit boards is the default, and the finest bit, or a 30° V-bit with a tip of 0.1 mm when the space has none; below it, the resulting rules: "Traces 0.6 mm, gaps 0.4 mm", and a warning when the board is larger than the travel of the machine
@ E4 edit
~ Parts side | "Bare side (solder on the copper side)", "Copper side" | the bare side is the [-default-]{+default;+} [-on-]{+not shown for+} a [-single-sided-]{+double-sided+} board
@ E5 edit
~ Priority | "Fewest jumpers", "Smallest board" | Fewest jumpers is the [-default-]{+default; Smallest board counts only with Fit to parts+}
@ E6 edit
~ Rail names | one row per rail in use [-without-]{+whose+} [-a-]{+net+} [-name-]{+is not clear+} | "5V", "3V3", "GND" or a typed name; shown only when {+there is such +}a [-rail-]{+rail,+} [-has-]{+with+} [-no-]{+what+} [-name-]{+is on it; a row stays after it was named+}
@ E7 edit
~ Promote | — | creates the board and opens it; disabled while a field is not [-valid-]{+valid; a refusal is shown in the dialog, which stays open+}
@ E8 edit
~ Perfboard size | [-columns-]{+"Fit to parts" or "Columns+} × [-rows-]{+rows" with two numbers+} | replaces E1 to E5 when Perfboard was chosen; [-"Fit-]{+Fit+} to [-parts"-]{+parts+} is the default
@ S1 edit
~ state does not fit: the parts cannot fit the blank → "These parts need at least 62 × 41 mm. Pick a larger blank." under [-E1-]{+E1; for a perfboard in holes, under E8+}
@ S2 edit
~ state unplaced parts: some netlist parts are not on the breadboard → "2 parts are not on the breadboard: C1, C2. They will be added beside the [-others."-]{+others."; parts that no board takes are named in a line of their own+}
@ I2 edit
~ exit: the new board opens in SCR-ELEC-02 (or SCR-ELEC-01 for a perfboard) with its chip (CNC) in the tree; [-when auto layout is available, -]its result card follows{+ with auto layout (#131)+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -6,3 +6,3 @@
 VStack(alignment: .leading, spacing: 18) {
-  Framed(title: "Promote", width: 560) {
+  Framed(title: "Promote to a milled board", width: 560) {
     VBoxLayout(spacing: 12) {
@@ -24,4 +24,4 @@
           VBoxLayout(spacing: 5) {
-            HBoxLayout(spacing: 6) { Label("Rail + (bottom):").frame(width: 100); ComboBox(items: ["5V", "3V3", "GND"], currentText: "5V", editable: true) }
-            HBoxLayout(spacing: 6) { Label("Rail − (bottom):").frame(width: 100); ComboBox(items: ["5V", "3V3", "GND"], currentText: "GND", editable: true) }
+            HBoxLayout(spacing: 6) { Label("bottom + rail").frame(width: 100); ComboBox(items: ["5V", "3V3", "GND"], currentText: "5V", editable: true) }
+            HBoxLayout(spacing: 6) { Label("bottom − rail").frame(width: 100); ComboBox(items: ["5V", "3V3", "GND"], currentText: "GND", editable: true) }
           }
@@ -40,3 +40,3 @@
   }
-  OtherState(when: "When Perfboard was chosen, this replaces Board size to Priority", width: 560) {
+  OtherState(when: "Promote to a perfboard: this replaces Board size to Priority", width: 560) {
     FormLayout {
```
