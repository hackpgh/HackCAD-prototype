---
id: SCR-SHELL-02.CR-8
target: SCR-SHELL-02
kind: clarification
version: 0.16.7
date: 2026-12-21
issue: "#307"
summary: "design audit (#307): E clauses tagged in the mockups; a flow for each use case of a built feature"
pins: [definition@0.11.1]
from: 3ff1d32f6c0d
to: 54f879c67209
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -4,41 +4,100 @@
 
-AppWindow(type: "Woodworking", selected: "2 parts selected", hint: "Type the dado depth, then press Enter", numbered: true) tools: {
-  ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock")
-  ToolButton("Joinery", checked: true)
-  ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
-} left: {
-  HBoxLayout { Callout(5); Label("Model tree") }
-  TabWidget(selection: "Parts") {
-    Tab("Parts") {
-      TreeWidget {
-        TreeWidgetItem("Side panel L") { ProcessChip(process: "cut") }
-        TreeWidgetItem("Side panel R") { ProcessChip(process: "cut") }
-        TreeWidgetItem("Shelf × 3") { ProcessChip(process: "cut", on: true) }.selected()
-        TreeWidgetItem("Back panel") { ProcessChip(process: "CNC") }
-        TreeWidgetItem("Shelf pins × 12") { ProcessChip(process: "bought") }
+// The shared window of AppWindow, written out so that every region carries its clause (E1-E13).
+MainWindow {
+  MenuBar {
+    Menu("File"); Menu("Edit"); Menu("View"); Menu("Insert"); Menu("Project"); Menu("Help")
+    Callout(13)
+  }
+  .id("E13")
+  ToolBar {
+    TabBar(items: ["Model", "Assembly", "Drawing", "CAM"], selection: "Model").id("E1")
+    Callout(1)
+    ToolButton("Woodworking ▾").id("E2")
+    Callout(2)
+    Spacer()
+    LineEdit(placeholderText: "Search tools, parts, settings, help   Ctrl+K").frame(width: 330).id("E3")
+    Callout(3)
+    Spacer()
+  }
+  ToolBar {
+    HBoxLayout(spacing: 4) {
+      ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock")
+      ToolButton("Joinery", checked: true)
+      ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
+    }
+    .id("E4")
+    Callout(4)
+  }
+  HBoxLayout(spacing: 4) {
+    VBoxLayout(spacing: 4) {
+      HBoxLayout { Callout(5); Label("Model tree") }
+      TabWidget(selection: "Parts") {
+        Tab("Parts") {
+          TreeWidget {
+            TreeWidgetItem("Side panel L") { ProcessChip(process: "cut") }
+            TreeWidgetItem("Side panel R") { ProcessChip(process: "cut") }
+            TreeWidgetItem("Shelf × 3") { ProcessChip(process: "cut", on: true) }.selected()
+            TreeWidgetItem("Back panel") { ProcessChip(process: "CNC") }
+            TreeWidgetItem("Shelf pins × 12") { ProcessChip(process: "bought") }
+          }
+        }
+        Tab("Sketches") { Label("") }
       }
+      .id("E5").frame(maxHeight: .infinity)
+      HBoxLayout { Callout(6); Label("Library") }
+      ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }.id("E6")
     }
-    Tab("Sketches") { Label("") }
+    .frame(width: 250)
+    VBoxLayout(spacing: 0) {
+      ZStack(alignment: .topTrailing) {
+        Image("SCR-SHELL-02/viewport.svg").resizable().frame(width: 904, height: 682).id("E7")
+        HStack(spacing: 6) {
+          Callout(8)
+          Image("shared/cube.svg").frame(width: 64, height: 64).id("E8")
+        }
+        .padding(10)
+      }
+      .frame(maxWidth: .infinity, maxHeight: .infinity)
+      HBoxLayout(spacing: 6) {
+        Label("Type the dado depth, then press Enter")
+        Callout(10)
+      }
+      .padding(6).frame(maxWidth: .infinity, alignment: .leading).id("E10")
+    }
+    .frame(maxWidth: .infinity, maxHeight: .infinity)
+    VBoxLayout(spacing: 4) {
+      HBoxLayout { Callout(9); Label("Properties") }
+      VBoxLayout(spacing: 10) {
+        StepCard(title: "Dado joint", done: ["1 Pick the joint", "2 Pick the side panel", "3 Pick the shelf"], now: "4 Set the depth")
+        FormLayout {
+          FormRow("Depth:") { LineEdit("1/4 in").state(.focused) }
+          FormRow("Width:") { LineEdit("23/32 in") }
+          FormRow("Fit:") { ComboBox(items: ["Snug", "Loose"], currentText: "Snug") }
+        }
+        Spacer()
+        HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+      }
+      .padding(6).frame(maxHeight: .infinity).id("E9")
+    }
+    .frame(width: 270)
   }
-  .id("E5").frame(maxHeight: .infinity)
-  HBoxLayout { Callout(6); Label("Library") }
-  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }.id("E6")
-} viewport: {
-  Viewport(picture: "SCR-SHELL-02/viewport.svg", numbered: true)
-} right: {
-  HBoxLayout { Callout(9); Label("Properties") }
-  VBoxLayout(spacing: 10) {
-    StepCard(title: "Dado joint", done: ["1 Pick the joint", "2 Pick the side panel", "3 Pick the shelf"], now: "4 Set the depth")
-    FormLayout {
-      FormRow("Depth:") { LineEdit("1/4 in").state(.focused) }
-      FormRow("Width:") { LineEdit("23/32 in") }
-      FormRow("Fit:") { ComboBox(items: ["Snug", "Loose"], currentText: "Snug") }
+  .frame(maxHeight: .infinity)
+  ToolBar {
+    Label("History").bold()
+    HBoxLayout(spacing: 4) {
+      Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1 · preview", state: "active")
+      RollbackBar()
     }
+    Callout(11)
+  }
+  .id("E11")
+  StatusBar {
+    Label("Saved")
     Spacer()
-    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+    Label("in · 1/32")
+    Spacer()
+    Label("2 parts selected")
+    Callout(12)
   }
-  .padding(6).frame(maxHeight: .infinity).id("E9")
-} history: {
-  Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1 · preview", state: "active")
-  RollbackBar()
+  .id("E12")
 }
```
