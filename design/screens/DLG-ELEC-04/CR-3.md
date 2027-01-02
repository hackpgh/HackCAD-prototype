---
id: DLG-ELEC-04.CR-3
target: DLG-ELEC-04
kind: revision
version: pending
date: 2027-01-01
issue: 124
summary: "As built (#124): Displays beside controls and ports, and Measure my display"
pins: [definition@0.12.4]
from: 12dd6116afcb
to: 9e9662d86a94
---

## Clauses

@ meta.serves
- [F-ELEC-5]
+ [F-ELEC-5, F-ELEC-7 (E7 E11 S7)]
@ E1 edit
~ Controls of the board | the buttons, switches and sticks on the [-board-]{+board, or its displays+} | a list with a tick for each opening, in the order of the parts; "One cap for the whole D-pad" makes one row of the [-four-]{+four; the row of a display says the size of its window, such as "window 108 mm × 64.8 mm"+}
@ E2 edit
~ Clearance | "Clearance: cap size +" | a value field, 0.4 mm by default, over the full width of the cap; changes the preview and the section at [-once-]{+once; for displays it reads "Clearance: picture +" and is 0 mm by default+}
@ E7 edit
~ Openings for | "From board" for its controls, "Ports" for its [-ports;-]{+ports, "Displays" for the pictures of its displays;+} the board, and the part that the openings go into | one board alone is picked already
@ E11 insert after E10
+ Measure my display | a button under the list of displays, only for displays | opens DLG-ELEC-08; the display is in the project afterwards and can be picked as the board
@ S5 edit
~ state no board: the project has no board with [-controls-]{+controls, ports+} or [-ports-]{+a display+} → the hint bar says what to place first, and OK is disabled
@ S7 insert after S6
+ state no display: for displays, when the picked board has none or none is there → "The library knows no display here. Measure yours: it takes seven readings." above E11
@ I2 edit
~ exit: OK adds one Cutout feature that follows the [-controls-]{+controls, ports+} or [-ports;-]{+displays;+} its step opens the same settings

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -27,3 +27,3 @@
     VBoxLayout(spacing: 5) {
-      ComboBox(items: ["From board", "Ports"], currentText: "From board")
+      ComboBox(items: ["From board", "Ports", "Displays"], currentText: "From board")
       ComboBox(items: ["Controller board"], currentText: "Controller board")
@@ -63,2 +63,3 @@
     Separator()
+    HBoxLayout(spacing: 6) { Label("For displays:"); PushButton("Measure my display").id("E11"); Callout(11); Spacer() }
     HBoxLayout(spacing: 6) { Label("Stick travel:"); Text("✓ Full travel").foregroundStyle(.green).id("E5"); Callout(5); Spacer() }
--- a/prose.md
+++ b/prose.md
@@ -1,3 +1,3 @@
-This dialog cuts an opening for every button and stick on a board, or for every port that meets the picked shell. A live section shows how the switch, the cap and the opening stack up.
+This dialog cuts an opening for every button and stick on a board, for every port that meets the picked shell, or a window for the picture of every display. A live section shows how the switch, the cap and the opening stack up.
 
-A wrong opening is found out after hours of printing, so the dialog says what it has checked and what it has not. The rows for ports (E9) take the place of the controls, the cap, the clearance and the section; they look as in the enclosure dialog (DLG-ELEC-03).
+A wrong opening is found out after hours of printing, so the dialog says what it has checked and what it has not. The rows for ports (E9) take the place of the controls, the cap, the clearance and the section; they look as in the enclosure dialog (DLG-ELEC-03). For displays only the list, the clearance and the chamfer are there, because a window has no cap. It lies around the middle of the picture, which on many displays is not the middle of the glass.
```
