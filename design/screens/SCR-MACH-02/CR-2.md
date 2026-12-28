---
id: SCR-MACH-02.CR-2
target: SCR-MACH-02
kind: correction
version: pending
date: 2026-12-28
issue: "#85"
summary: "as built (#85): the tool Tolerance opens from a face, a label, the lists of parts and sizes, or the menu of a sketch dimension; the result stands above the fits; own values in place of a fit are marked with a way back; the sheet shows the tolerance in its properties and has no tools of its own for it"
pins: [definition@0.12.3]
from: 849b1cded9bc
to: ca928bb406e5
---

## Clauses

@ E1 edit
~ Tolerance type | [-a-]{+the+} [-selected-]{+size+} [-dimension-]{+that is chosen, by its face, its label in the view, or the lists of parts and sizes above+} | "None", "±", "Plus and minus", "Limits", "Fit"
@ E2 edit
~ Value fields | — | one or two [-numbers;-]{+numbers or formulas: "±", or "Upper" and "Lower", or "Largest" and "Smallest";+} the line "21.95 to 22.05"
@ E3 edit
~ Fit list | size and type of the geometry | rows by [-purpose:-]{+purpose, from loose to fixed:+} "Sliding · H7/g6", "Locating · H7/h6", "Press · H7/p6"; each with a one-line use
@ E4 edit
~ Code fields | — | [-"Hole-]{+"Hole"+} [-H7",-]{+and+} [-"Shaft-]{+"Shaft",+} [-g6"-]{+each a list of the codes in the table,+} for those who [-know-]{+know; below the fit list+}
@ E5 replace
- Result | — | "22.000 to 22.021", and for a pair "gap 0.007 to 0.041"
+ Result | — | "Hole 22.000 to 22.021 mm", "Shaft 21.980 to 21.993 mm" and "Gap 0.007 to 0.041 mm"; an overlap is named as such; above the fit list, so that it is in sight while a row is chosen; on hover the standard and its edition
@ S1 edit
~ state out of range: the size is outside the tables → "Fits cover [-1-]{+sizes above 0 and up+} to 120 mm" and the typed types remain
@ S4 insert after S3
+ state own values: typed values stand in place of those of a fit → "Your own values: H7 is +0.021 / 0.000" and "Back to H7"
@ I1 replace
- entry: select a dimension, or a bore ▸ "Fit"
+ entry: the tool "Tolerance", with the bore that is selected; or "Tolerance…" in the menu of a dimension in a sketch; or "Tolerance in the model…" beside a dimension of a sheet that comes from the model
@ I3 replace
- Enter commits; Esc restores the former tolerance
+ Enter commits and the tool stays for the next size; Esc restores the former tolerance, and once more ends the tool

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -11,3 +11,3 @@
     VStack(alignment: .leading, spacing: 1) { Text(selected ? "✓ \(name)" : name).bold(); Text(use).font(.caption) }
-      .padding(.horizontal, 7).padding(.vertical, 4).frame(width: 256, alignment: .leading).background(selected ? .blue.opacity(0.18) : .surface).border(selected ? .blue : .separator, width: selected ? 2 : 1)
+      .padding(.horizontal, 7).padding(.vertical, 4).frame(width: 226, alignment: .leading).background(selected ? .blue.opacity(0.18) : .surface).border(selected ? .blue : .separator, width: selected ? 2 : 1)
   }
@@ -17,3 +17,3 @@
   ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet")
-  ToolButton("Hole"); ToolButton("Fit", checked: true); ToolButton("Mark as machined"); ToolButton("Insert part"); ToolButton("Pattern")
+  ToolButton("Hole"); ToolButton("Tolerance", checked: true); ToolButton("Mark as machined"); ToolButton("Insert part"); ToolButton("Pattern")
 } left: {
@@ -31,4 +31,8 @@
   Label("Properties")
-  VBoxLayout(spacing: 8) {
+  VBoxLayout(spacing: 6) {
     HStack(spacing: 8) { Head(title: "Tolerance"); Callout(1) }
+    FormLayout {
+      FormRow("Part:") { ComboBox(items: ["Side plate", "X beam"], currentText: "Side plate") }
+      FormRow("Size:") { ComboBox(items: ["Bore · diameter · Ø22 H7"], currentText: "Bore · diameter · Ø22 H7") }
+    }
     VStack(alignment: .leading, spacing: 4) {
@@ -38,15 +42,22 @@
     .id("E1")
-    HStack(spacing: 6) { HStack(spacing: 6) { Label("Plus"); LineEdit("0.021").frame(width: 62); Label("Minus"); LineEdit("0").frame(width: 62) }.id("E2"); Callout(2) }
-    HStack(spacing: 8) { Head(title: "Fit"); Callout(3) }
-    VStack(spacing: 0) {
-      FitRow(name: "Sliding · H7/g6", use: "Moves by hand, without play you can feel", selected: true)
-      FitRow(name: "Locating · H7/h6", use: "Goes together by hand, stays in line")
-      FitRow(name: "Press · H7/p6", use: "Pushed in with a press, stays put")
+    HStack(spacing: 6) { VStack(alignment: .leading, spacing: 2) { Text("Hole 22.000 to 22.021 mm"); Text("Shaft 21.980 to 21.993 mm"); Text("Gap 0.007 to 0.041 mm") }.id("E5"); Callout(5) }
+    HStack(spacing: 6) {
+      VStack(spacing: 0) {
+        FitRow(name: "Running · H8/f7", use: "Turns and stays centred")
+        FitRow(name: "Sliding · H7/g6", use: "Slides by hand with almost no play", selected: true)
+        FitRow(name: "Locating · H7/h6", use: "Goes together by hand and comes apart again")
+        FitRow(name: "Press · H7/p6", use: "Pushed in with a press and stays put")
+      }
+      .id("E3")
+      Callout(3)
     }
-    .id("E3")
-    HStack(spacing: 6) { HStack(spacing: 6) { Label("Hole"); LineEdit("H7").frame(width: 62); Label("Shaft"); LineEdit("g6").frame(width: 62) }.id("E4"); Callout(4) }
-    HStack(spacing: 8) { Head(title: "Result"); Callout(5) }
-    VStack(alignment: .leading, spacing: 3) { Text("22.000 to 22.021"); Text("gap 0.007 to 0.041") }.id("E5")
-    HStack(spacing: 8) { Head(title: "Gap"); Callout(6) }
-    Image("SCR-MACH-02/gap.svg").resizable().frame(width: 242, height: 130).id("E6")
+    HStack(spacing: 6) { HStack(spacing: 6) { Label("Hole"); ComboBox(items: ["H7", "H8", "H9", "H11"], currentText: "H7").frame(width: 62); Label("Shaft"); ComboBox(items: ["g6", "h6", "p6"], currentText: "g6").frame(width: 62) }.id("E4"); Callout(4) }
+    HStack(spacing: 6) { Image("SCR-MACH-02/gap.svg").resizable().frame(width: 200, height: 107).id("E6"); Callout(6) }
+    Separator()
+    HStack(spacing: 6) { Text("After ±, Plus and minus or Limits, in place of the fits:").font(.caption); Callout(2) }
+    VStack(alignment: .leading, spacing: 4) {
+      HStack(spacing: 6) { Label("Upper"); LineEdit("0.021").frame(width: 70); Label("Lower"); LineEdit("0").frame(width: 70) }
+      Text("22.000 to 22.021")
+    }
+    .id("E2")
     Spacer()
@@ -56,3 +67,3 @@
 } history: {
-  Step(label: "Plate"); Step(label: "Ribs"); Step(label: "Fillets"); Step(label: "Machined"); Step(label: "Fit · preview", state: "active")
+  Step(label: "Plate"); Step(label: "Ribs"); Step(label: "Fillets"); Step(label: "Machined"); Step(label: "Bore", state: "active")
   RollbackBar()
--- a/prose.md
+++ b/prose.md
@@ -1 +1,6 @@
-Purpose first, code beside it, numbers always visible.
+Purpose first, code beside it, numbers always visible: what the chosen pair comes to stands above the long list of fits, not below it.
+The list goes from loose to fixed and says in plain words what each fit does; the codes are there for those who know them.
+
+The tool is called "Tolerance", as a fit is one of the ways to give one. It works on every typed size of a part; the lists of parts and
+sizes reach the ones that no face stands for. A dimension that only a sheet has gets the same panel in the properties of the sheet
+(SCR-DRAW-01.E7).
```
