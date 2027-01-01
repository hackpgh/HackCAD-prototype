---
id: SCR-ELEC-04.CR-2
target: SCR-ELEC-04
kind: correction
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): linking a KiCad or STEP file works, from the card in Add board and from the suggestion above 50 connections; the refusals, the panel, the banner and the states after an undone reload and for a file on another computer as they are shown"
pins: [definition@0.12.4]
from: b25918f96c05
to: 9908cdcec13d
---

## Clauses

@ E1 edit
~ Linked chip | "Linked · KiCad" | [-violet,-]{+violet with a small lock,+} on the panel and beside the board in the tree; hovering shows the [-file's-]{+path+} [-path-]{+of the file, when it was saved+} and [-its-]{+the+} last change
@ E2 edit
~ Reload banner | the changes found | above the viewport: "Controller board reloaded from KiCad: 2 parts moved, 1 hole added." with Show changes and [-Dismiss-]{+Dismiss; with nothing moved it says "no part and no hole changed"+}
@ E3 replace
- Show changes | added, removed and moved parts, holes and connectors | a list; clicking a row zooms to it
+ Last changes | added, removed and moved parts, holes and connectors, another height or size, and another outline or thickness | a list with one row for each, such as "Moved · SW1", "Moved · connector J1" and "Added · hole H5"; clicking a row zooms to it; Show changes in the banner brings it into view
@ E4 edit
~ Make a copy | — | asks "The copy can be edited here and will no longer follow KiCad." with Make a copy and [-Cancel-]{+Cancel, in the line above the board+}
@ E6 replace
- Parts list | designator, part and height from the file | read-only; a height that was estimated is marked "estimated"
+ Parts | designator and height from the file | read-only; a height that nobody gave is marked, such as "U1 · 2 mm estimated"; clicking a row selects the part; below the list, under "Not taken from the file:", one sentence for everything that was left out or simplified, with its place in the file
@ S1 edit
~ state up to date: no banner; the panel reads [-"Up-]{+"✓ Up+} to date · saved [-14:32"-]{+14:32", or the day when it was not saved today+}
@ S3 edit
~ state cannot reload: the changed file does not read → amber banner "The KiCad file changed but can't be read. Still showing the last good version." with Try [-again-]{+again; the panel adds the first problem that was found; the next change of the file is read without a click+}
@ S4 edit
~ state broken references: something [-the-]{+that+} [-case-]{+a+} [-relied-]{+step+} [-on-]{+used+} is gone → the banner adds "1 [-opening-]{+step+} lost [-its-]{+what+} [-connector:-]{+it+} [-USB-C."-]{+used: NAME (ITEM)." with the names of the step and of the item,+} and the [-feature-]{+step+} turns red in History
@ S6 insert after S5
+ state reload undone: the board was put back with Undo → the panel reads "The KiCad file is not the one shown, as a reload was undone." with Reload; nothing is reloaded until the file changes again or Reload is clicked
@ S7 insert after S6
+ state on another computer: the path leads to another computer → "pocket-arcade.kicad_pcb is on another computer, which is asked only when you click Reload." with the version that is shown, and Reload

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -10,3 +10,3 @@
   ToolButton("Board")
-  ToolButton("Place part").disabled(); ToolButton("Pin map").disabled(); ToolButton("Route").disabled(); ToolButton("Make jumper").disabled(); ToolButton("Auto layout ▾").disabled()
+  ToolButton("Place part").disabled(); ToolButton("Pin map").disabled(); ToolButton("Route").disabled()
   ToolButton("Enclosure"); ToolButton("Design check"); ToolButton("Board to 3D")
@@ -41,7 +41,8 @@
     Label("pocket-arcade.kicad_pcb")
+    Text("✓ Up to date · saved 14:32").foregroundStyle(.green)
     HBoxLayout { PushButton("Make a copy").id("E4"); Callout(4); Spacer() }
     Separator()
-    HBoxLayout { Label("Show changes").bold(); Callout(3) }
+    HBoxLayout { Label("Last changes").bold(); Callout(3) }
     ListWidget {
-      ListWidgetItem("Moved · SW9 Start").selected(); ListWidgetItem("Moved · SW10 Select"); ListWidgetItem("Added · hole H5, 3.2 mm")
+      ListWidgetItem("Moved · SW9").selected(); ListWidgetItem("Moved · SW10"); ListWidgetItem("Added · hole H5")
     }
@@ -50,3 +51,8 @@
     HBoxLayout { Label("Parts").bold(); Callout(6) }
-    TableView(columns: ["Part", "Height"], rows: [["U1 Pi Zero 2 W", "5.0 mm"], ["U2 ADC", "1.8 mm"], ["J1 USB-C", "3.2 mm"], ["J2 microSD", "1.9 mm"], ["SW1–4 D-pad", "4.3 mm"], ["SW5–8 A, B, X, Y", "4.3 mm"], ["SW9 Start", "4.3 mm"], ["SW10 Select", "4.3 mm"], ["SW11 Power", "4 mm estimated"], ["JS1 Thumbstick", "12 mm estimated"]], rowHeaders: false).id("E6")
+    ListWidget {
+      ListWidgetItem("J1 · 3.2 mm"); ListWidgetItem("J2 · 1.9 mm"); ListWidgetItem("JS1 · 2 mm estimated"); ListWidgetItem("SW1 · 4.3 mm"); ListWidgetItem("SW9 · 4.3 mm"); ListWidgetItem("SW10 · 4.3 mm"); ListWidgetItem("U1 · 5 mm"); ListWidgetItem("U2 · 1.8 mm")
+    }
+    .id("E6")
+    Label("Not taken from the file:
+2 copper areas are not shown.").foregroundStyle(.secondary)
     Spacer()
@@ -64,3 +70,3 @@
       Spacer()
-      PushButton("Locate file").id("E5"); Callout(5)
+      PushButton("Locate file").id("E5"); Callout(5); PushButton("Dismiss")
     }
@@ -68,4 +74,22 @@
   }
-  OtherState(when: "The panel with no change to report", width: 300) {
-    HBoxLayout { Text("✓ Up to date · saved 14:32").foregroundStyle(.green); Spacer() }
+  OtherState(when: "The banner when the changed file cannot be read", width: 700) {
+    HBoxLayout(spacing: 10) {
+      Text("⚠").foregroundStyle(.orange)
+      Label("The KiCad file changed but can't be read. Still showing the last good version.").bold()
+      Spacer()
+      PushButton("Try again"); PushButton("Dismiss")
+    }
+    .padding(8).border(.orange)
+  }
+  OtherState(when: "The panel after a reload was undone", width: 300) {
+    VBoxLayout(spacing: 6) {
+      Text("The KiCad file is not the one shown, as a reload was undone.").foregroundStyle(.orange)
+      HBoxLayout { PushButton("Reload"); Spacer() }
+    }
+  }
+  OtherState(when: "Make a copy is disabled on a board with more than two copper layers", width: 300) {
+    VBoxLayout(spacing: 6) {
+      HBoxLayout { PushButton("Make a copy").disabled(); Spacer() }
+      Text("This board has 4 copper layers. HackCAD boards have one or two.").foregroundStyle(.secondary)
+    }
   }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,7 @@
 This panel and its banner belong to a board that is linked from KiCad. They show where the board comes from, what the last reload changed, and how to take an editable copy.
+
+A board from KiCad uses the page of SCR-ELEC-02, with its editing tools disabled. The panel takes the place of the settings of the board. Design check stays enabled, but only says that KiCad checks this board.
+
+HackCAD never guesses in silence: what it cannot read in the file is listed under the parts, such as copper areas, traces on inner layers or a part without a 3D model. The sentences give the place as KiCad shows it, with y pointing down.
+
+The banner and the amber states are kept by the window and not by the project. They are worked out again when the project is opened.
```
