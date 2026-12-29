---
id: SCR-ELEC-02.CR-2
target: SCR-ELEC-02
kind: revision
version: pending
date: 2026-12-28
issue: 116
summary: "as built (#116): layers are buttons with the side that is drawn on, the bit has fields of its own, Board to 3D stands above the board, connections made are counted in the panel"
pins: [definition@0.12.3]
from: 926de351b013
to: 2026a43cdd4d
---

## Clauses

@ E2 replace
- Outline fields | width, height and corner radius | typed while the outline is dragged; Tab moves to the next field
+ Outline fields | outline (a rectangle, or a sketch of the project), width, height, corner radius and thickness; "Add hole" and "Keep-out area" | typed while the outline is dragged, and a typed value stays while the drag goes on; Tab moves to the next field; a new board starts with 100 × 60 mm and 3 mm corners
@ E4 replace
- Layer switch | Top copper, Bottom copper, Silkscreen, Drill | shows or hides a layer; the active copper layer is drawn on top, and X swaps top and bottom
+ Layers | "Top copper", "Bottom copper", "Other side", "Silkscreen", "Drill" | the pressed copper layer is the one that is drawn on: it is on top and cannot be hidden, and X swaps the two; Other side shows or hides the copper of the other side; a board with one copper layer has it on the bottom, and Top copper then offers a second layer; Fit beside them shows the whole board
@ E5 edit
~ Part panel | the selected part | X, Y, [-Rotation and-]{+Rotation,+} Side (Top, [-Bottom);-]{+Bottom), Height and Take off the board;+} X and Y are measured from the board's centre{+ to the middle of the part, for a control to the middle of its shaft or lever+}
@ E6 edit
~ Rules | width and clearance from the bit | [-"Width-]{+two+} [-0.6-]{+fields,+} [-mm",-]{+below+} [-"Clearance 0.4 mm", with-]{+them+} "From the 30° V-bit at 0.1 [-mm";-]{+mm" and "Change bit" with the kind, angle, tip or diameter and depth of the bit;+} a smaller value is refused with the smallest [-allowed-]{+allowed, which a button takes+}
@ E7 replace
- Route panel | the selected net | its connections, Assist, Lock trace, Via, and Width
+ Route panel | the selected trace, via or keep-out area, or the traces that are drawn next | its net, Assist, Width, Layer on a two-layer board, Lock, Delete, and Via while drawing
@ E8 edit
~ Design check result | the last check | "0 errors · 0 unrouted", or a list; clicking a row zooms to the place{+ and offers what repairs it+}
@ E9 edit
~ Airwires | connections not yet made | dashed blue lines{+ from pad to pad, on the paper+}
@ E16 edit
~ Board to 3D | [-—-]{+on+} [-|-]{+the+} [-makes-]{+strip above+} the board{+ | shows the board as+} a solid with component [-bodies-]{+bodies,+} and lists parts without a known height
@ E19 edit
~ Connections [-row in the tree-]{+made+} | connections made of the total | [-"Connections 9-]{+"9+} / [-10";-]{+10"+} [-trace segments are listed only when-]{+in+} the [-row-]{+panel+} [-is-]{+of+} [-expanded-]{+the board+}
@ S1 edit
~ state new board: no outline yet → millimetre grid and the hint "Drag a rectangle from the centre, or type the [-size."-]{+size", with OK and Cancel below the fields+}
@ S2 edit
~ state no bit chosen: the project has no machine and bit → the rules read [-"0.6-]{+0.6+} [-/-]{+mm and+} 0.4 mm [-·-]{+with+} [-not-]{+"Not+} checked against a bit" [-with-]{+and+} [-Choose-]{+"Choose+} [-bit-]{+bit"+}
@ I1 edit
~ entry: Board in the switcher, a board in the [-tree,-]{+tree or its step,+} promotion, or [-Add-]{+Board, Place part, Route and Design check in the toolbar; a tool that is not of the+} board{+ shows the model again+}
@ I2 edit
~ drag parts from the [-library;-]{+library, or click one that is not on the board yet;+} dashed guides appear when centres line up with another [-part;-]{+part within 0.5 mm;+} a connector within 3 mm of the outline {+turns outward and +}snaps to it
@ I3 edit
~ F puts the selected part on the other side; R turns it by [-90°-]{+90°, also before it is put down+}
@ I4 edit
~ with Route, click a pad, click to bend, and finish on a pad; {+Shift keeps to 45°, Backspace takes the last bend back, Esc gives the trace up; +}V drops a via on a two-layer [-board-]{+board; a pad of another net is refused with the reason, and one that no net joins offers "Connect and finish"+}
@ I6 edit
~ drag a trace segment {+or a bend +}to move [-it;-]{+it, a double-click adds a bend;+} right-click a net ▸ Delete and re-route, {+Lock, Add a via here +}or [-Lock trace;-]{+Delete;+} Tidy routing re-routes every trace that is not locked
@ A1 edit
~ arrow keys move the selected part {+or hole +}by one [-grid step-]{+millimetre+} (0.1 mm with [-Shift);-]{+Shift)+} [-its-]{+and Tab goes to the next item; the+} position is announced

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -12,3 +12,2 @@
   ToolButton("Place from case"); ToolButton("Design check"); ToolButton("Build sheet")
-  ToolButton("Board to 3D").id("E16"); Callout(16)
   ToolButton("Mill this board").disabled().id("E17"); Callout(17)
@@ -28,3 +27,2 @@
       TreeWidgetItem("J1 jumper")
-      TreeWidgetItem("Connections 63 / 64", hasChildren: true) { Callout(19) }.id("E19")
     }
@@ -41,4 +39,4 @@
       Spacer()
-      HBoxLayout(spacing: 10) {
-        CheckBox("Top copper", checked: true); CheckBox("Bottom copper", checked: true); CheckBox("Silkscreen", checked: true); CheckBox("Drill", checked: true)
+      HBoxLayout(spacing: 4) {
+        PushButton("Top copper", default: true); PushButton("Bottom copper"); PushButton("Other side", default: true); PushButton("Silkscreen", default: true); PushButton("Drill", default: true)
       }
@@ -46,2 +44,3 @@
       Callout(4)
+      PushButton("Fit"); PushButton("Board to 3D").id("E16"); Callout(16)
     }
@@ -65,3 +64,4 @@
         HBoxLayout(spacing: 4) { Label("Width:"); LineEdit("220 mm"); Label("Height:"); LineEdit("88 mm") }
-        HBoxLayout(spacing: 4) { Label("Corner radius:").frame(width: 84); LineEdit("22 mm") }
+        HBoxLayout(spacing: 4) { Label("Corner radius:").frame(width: 84); LineEdit("22 mm"); Label("Thickness:"); LineEdit("1.6 mm") }
+        HBoxLayout(spacing: 4) { PushButton("Add hole"); PushButton("Keep-out area") }
       }
@@ -70,3 +70,3 @@
     }
-    HBoxLayout(spacing: 4) { Label("Layers:"); ComboBox(items: ["1 (single-sided)", "2 (double-sided)"], currentText: "2 (double-sided)").id("E3"); Callout(3) }
+    HBoxLayout(spacing: 4) { Label("Copper layers:"); ComboBox(items: ["1 (single-sided)", "2 (double-sided)"], currentText: "2 (double-sided)").id("E3"); Callout(3) }
     Separator()
@@ -78,2 +78,4 @@
       HBoxLayout(spacing: 4) { Label("Side:"); ComboBox(items: ["Top", "Bottom"], currentText: "Top") }
+      HBoxLayout(spacing: 4) { Label("Height:"); LineEdit("3 mm") }
+      PushButton("Take off the board")
     }
@@ -83,4 +85,5 @@
     VBoxLayout(spacing: 3) {
-      Label("Width 0.6 mm  ·  Clearance 0.4 mm")
+      HBoxLayout(spacing: 4) { Label("Width:"); LineEdit("0.6 mm"); Label("Clearance:"); LineEdit("0.4 mm") }
       Text("From the 30° V-bit at 0.1 mm").foregroundStyle(.secondary)
+      PushButton("Change bit")
     }
@@ -91,4 +94,4 @@
       Label("U2 SCL to Pi GPIO 3")
-      HBoxLayout(spacing: 4) { PushButton("Assist"); PushButton("Lock trace"); PushButton("Via") }
-      HBoxLayout(spacing: 4) { Label("Width:"); LineEdit("0.6 mm") }
+      HBoxLayout(spacing: 4) { PushButton("Assist"); PushButton("Lock"); PushButton("Delete") }
+      HBoxLayout(spacing: 4) { Label("Width:"); LineEdit("0.6 mm"); Label("Layer:"); ComboBox(items: ["Top copper", "Bottom copper"], currentText: "Top copper") }
     }
@@ -103,3 +106,4 @@
     Separator()
-    HBoxLayout { Label("Design check").bold(); Callout(8) }
+    HBoxLayout(spacing: 4) { HBoxLayout(spacing: 4) { Label("Connections made:"); Label("63 / 64") }.id("E19"); Callout(19) }
+    HBoxLayout { PushButton("Design check"); Callout(8) }
     VBoxLayout(spacing: 4) {
--- a/prose.md
+++ b/prose.md
@@ -1 +1,9 @@
 The board view is where a one- or two-layer board is drawn, routed and checked. The same view shows boards linked from KiCad, with editing turned off.
+
+The view covers the 3D view of the Model workspace; the panel on the right belongs to it. The four tools Board, Place part, Route and Design check open it, and Board to 3D or any other tool goes back to the model.
+
+The colours are our own: bare board green, top copper orange, bottom copper plum, guides magenta, faults red, connections still open blue. Parts on the bottom have a dashed outline, so that a side is never told by its colour alone. The size and corner of a new board are our own values too.
+
+In the running app a part that is dragged keeps its traces where they are; stretching them is the next step (S5).
+
+The picture also shows what later issues add: the switcher, Assist, jumpers, overlaps, gaps, the case and KiCad.
```
