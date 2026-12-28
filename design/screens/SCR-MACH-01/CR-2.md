---
id: SCR-MACH-01.CR-2
target: SCR-MACH-01
kind: correction
version: pending
date: 2026-12-28
issue: "#84"
summary: "as built (#84): metal sizes from two dealers' lists with the alloys they name, the length in the properties of the tool Metal bar, metal kept out of the lists for wood"
pins: [definition@0.12.3]
from: c373694aaa33
to: f6e62dc0e8d6
---

## Clauses

@ E2 edit
~ Size list | the shape's sizes | inch and metric [-groups;-]{+groups, each in one block;+} the [-project's -]units [-first-]{+of the project first; a ✓ after the one in use+}
@ E3 replace
- Alloy | — | "Aluminium 6061-T6", "Steel 1018", "Stainless 304", "Brass 360"
+ Alloy | what the source of the size sells | such as "Aluminium 6061-T6", "Steel 1018", "Stainless 304", "Brass 360"; every known alloy for a size of the space or of one's own
@ E4 edit
~ Length | — |{+ in the properties of the tool Metal bar:+} a field that takes a [-formula-]{+formula; under it Width, for a plate only+}
@ S2 edit
~ state error: the length is 0 or empty → red field, "Enter a [-length"-]{+length"; for a plate also "Enter a width"+}
@ I1 edit
~ drag a size into the view, or double-click it → {+the tool Metal bar with +}a bar at the origin, {+beside what is there when there is something, +}its length ready to type
@ I2 edit
~ "Use this stock" → sets it for the selected part, as for [-wood-]{+wood; with nothing selected → the same as I1+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,4 +5,4 @@
 
-AppWindow(type: "Machining", selected: "Flat bar 1/4 × 2 in", units: "in · 1/32", hint: "Type the bar's length, then press Enter") tools: {
-  ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Fit"); ToolButton("Mark as machined"); ToolButton("Insert part"); ToolButton("Pattern")
+AppWindow(type: "Machining", selected: "Flat bar 1/4 × 2 in", units: "in · 1/32", hint: "Type the length, then press Enter") tools: {
+  ToolButton("Metal bar"); ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Fit"); ToolButton("Mark as machined"); ToolButton("Insert part"); ToolButton("Pattern")
 } left: {
@@ -26,3 +26,3 @@
       Text("Inch").bold().padding(.horizontal, 6)
-      ListWidgetItem("1/8 × 1 in"); ListWidgetItem("3/16 × 1 1/2 in"); ListWidgetItem("✓ 1/4 × 2 in").selected(); ListWidgetItem("3/8 × 3 in")
+      ListWidgetItem("1/8 × 1 in"); ListWidgetItem("3/16 × 1 1/2 in"); ListWidgetItem("1/4 × 2 in ✓").selected(); ListWidgetItem("3/8 × 3 in")
       Text("Metric").bold().padding(.horizontal, 6)
@@ -33,4 +33,2 @@
     ComboBox(items: ["Aluminium 6061-T6", "Steel 1018", "Stainless 304", "Brass 360"], currentText: "Aluminium 6061-T6").frame(width: 232).id("E3")
-    HStack(spacing: 8) { Text("Length").bold(); Callout(4) }
-    LineEdit("plate_l + 1/2 in").state(.focused).frame(width: 232).id("E4")
     Spacer()
@@ -46,2 +44,4 @@
     Label("Aluminium 6061-T6")
+    HStack(spacing: 8) { Text("Length").bold(); Callout(4) }
+    LineEdit("plate_l + 1/2 in").state(.focused).frame(width: 200).id("E4")
     Spacer()
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Works like the lumber shelf, so members learn it once.
+
+The shelf picks what the metal is, and the properties ask how long it is: the length stands beside OK, where every other tool has its sizes. The tool Metal bar in the toolbar takes the metal that the next part gets, or opens the shelf when there is none. The first length that is offered, 6 in or 150 mm, and the width of a plate, 4 in or 100 mm, are only a start. A round or square tube shares the button Tube; its sizes say which.
```
