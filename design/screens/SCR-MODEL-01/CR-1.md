---
id: SCR-MODEL-01.CR-1
target: SCR-MODEL-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 2b379295ca82
to: 34c8b68bea51
---

## Clauses

@ E3 edit
~ Toolbar | tools that fit the selection, in the order of the project type | with nothing selected it shows Sketch, Extrude, Revolve, Fillet, Hole, Shell, Pattern, Mirror, [-Insert.-]{+Insert part.+}

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,69 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/model"
+@Screen(title: "parts-tray — HackCAD", id: "SCR-MODEL-01", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Fillet 1", hint: "Click the edges to round") tools: {
+  HBoxLayout(spacing: 4) {
+    ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Revolve"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Shell"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
+  }
+  .id("E3")
+  Callout(3)
+} left: {
+  HBoxLayout { Callout(1); Label("Model tree") }
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("⚠ Tray", expanded: true) {
+          TreeWidgetItem("Tray body") { ProcessChip(process: "print", on: true); Image(systemName: "eye") }.selected()
+          TreeWidgetItem("Sketch 1") { Image(systemName: "eye.slash") }
+          TreeWidgetItem("Sketch 2") { Image(systemName: "eye.slash") }
+        }
+        TreeWidgetItem("Lid", expanded: true) {
+          TreeWidgetItem("Lid body") { ProcessChip(process: "print"); Image(systemName: "eye") }
+          TreeWidgetItem("Sketch 3") { Image(systemName: "eye.slash") }
+        }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .id("E1").frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
+} viewport: {
+  ViewBanner(kind: "red") {
+    Text("⚠").foregroundStyle(.red)
+    Text("Showing the last good model · Shell 1 needs attention").bold()
+    PushButton("Fix")
+    Callout(5)
+    Spacer()
+  }
+  .id("E5")
+  ZStack(alignment: .topLeading) {
+    ModelView(picture: "SCR-MODEL-01/viewport.svg", cube: "shared/cube-iso.svg", height: 648).id("E4")
+    HStack(alignment: .top, spacing: 6) {
+      FloatCard(width: 130) {
+        Text("Rename"); Text("Hide"); Text("Make a copy"); Text("Combine…"); Text("Split…"); Divider(); Text("Delete")
+      }
+      .id("E2")
+      Callout(2)
+    }
+    .padding(.top, 66).padding(.leading, 8)
+  }
+} right: {
+  HBoxLayout { Callout(6); Label("Fillet 1").bold() }
+  VBoxLayout(spacing: 10) {
+    FormLayout {
+      FormRow("A · 1 edge:") { LineEdit("r_top = 8").state(.focused) }
+      FormRow("Corners:") { ComboBox(items: ["Standard", "Smooth blend"], currentText: "Standard") }
+    }
+    Toggle("Tangent chain", isOn: true)
+    Spacer()
+    OkCancel()
+  }
+  .padding(6).frame(maxHeight: .infinity).id("E6")
+} history: {
+  Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Fillet 1", state: "active"); Step(label: "Shell 1", state: "failed")
+  Text("Hole 1").foregroundStyle(.secondary).padding(.horizontal, 6)
+  RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 648" width="904" height="648" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="904" height="648" fill="#f7f8fa"/><path d="M505.7 327L156.4 212.2L344.6 86.1L693.8 200.9z" fill="#9cc3ed" stroke="#9cc3ed"/><path d="M505.7 327L156.4 212.2M344.6 86.1L693.8 200.9M156.4 212.2L344.6 86.1" fill="none" stroke="#6b7278"/><path d="M559.4 561.9L559.4 402.6L747.6 276.5L747.6 435.8z" fill="#6f8aa9" stroke="#6f8aa9"/><path d="M559.4 561.9L559.4 402.6M747.6 276.5L747.6 435.8M559.4 561.9L747.6 435.8" fill="none" stroke="#6b7278"/><path d="M514.1 330.5L505.7 327L693.8 200.9L702.2 204.4z" fill="#9ac1ec" stroke="#9ac1ec"/><path d="M514.1 330.5L505.7 327M693.8 200.9L702.2 204.4" fill="none" stroke="#6b7278"/><path d="M559.4 402.6L558.8 393.4L746.9 267.2L747.6 276.5z" fill="#718dac" stroke="#718dac"/><path d="M559.4 402.6L558.8 393.4M746.9 267.2L747.6 276.5" fill="none" stroke="#6b7278"/><path d="M522.3 335.3L514.1 330.5L702.2 204.4L710.4 209.2z" fill="#97bde7" stroke="#97bde7"/><path d="M522.3 335.3L514.1 330.5M702.2 204.4L710.4 209.2" fill="none" stroke="#6b7278"/><path d="M558.8 393.4L556.8 383.9L744.9 257.7L746.9 267.2z" fill="#7694b4" stroke="#7694b4"/><path d="M558.8 393.4L556.8 383.9M744.9 257.7L746.9 267.2" fill="none" stroke="#6b7278"/><path d="M530.1 341.4L522.3 335.3L710.4 209.2L718.2 215.2z" fill="#94b9e2" stroke="#94b9e2"/><path d="M530.1 341.4L522.3 335.3M710.4 209.2L718.2 215.2" fill="none" stroke="#6b7278"/><path d="M556.8 383.9L553.6 374.4L741.7 248.3L744.9 257.7z" fill="#7b9abc" stroke="#7b9abc"/><path d="M556.8 383.9L553.6 374.4M741.7 248.3L744.9 257.7" fill="none" stroke="#6b7278"/><path d="M537.3 348.5L530.1 341.4L718.2 215.2L725.4 222.4z" fill="#90b4db" stroke="#90b4db"/><path d="M537.3 348.5L530.1 341.4M718.2 215.2L725.4 222.4" fill="none" stroke="#6b7278"/><path d="M553.6 374.4L549.2 365.2L737.3 239.1L741.7 248.3z" fill="#81a1c5" stroke="#81a1c5"/><path d="M553.6 374.4L549.2 365.2M737.3 239.1L741.7 248.3" fill="none" stroke="#6b7278"/><path d="M543.7 356.5L537.3 348.5L725.4 222.4L731.8 230.4z" fill="#8baed4" stroke="#8baed4"/><path d="M543.7 356.5L537.3 348.5M725.4 222.4L731.8 230.4" fill="none" stroke="#6b7278"/><path d="M549.2 365.2L543.7 356.5L731.8 230.4L737.3 239.1z" fill="#86a8cc" stroke="#86a8cc"/><path d="M549.2 365.2L543.7 356.5M731.8 230.4L737.3 239.1" fill="none" stroke="#6b7278"/><path d="M156.4 429.4L559.4 561.9L559.4 402.6L558.8 393.4L556.8 383.9L553.6 374.4L549.2 365.2L543.7 356.5L537.3 348.5L530.1 341.4L522.3 335.3L514.1 330.5L505.7 327L156.4 212.2z" fill="#93b8e0" stroke="#6b7278"/><path d="M156.4 212.2L505.7 327L693.8 200.9L344.6 86.1z" fill="#b5d2f2" stroke="#6b7278"/><path d="M559.4 402.6L558.8 393.4L556.8 383.9L553.6 374.4L549.2 365.2L543.7 356.5L537.3 348.5L530.1 341.4L522.3 335.3L514.1 330.5L505.7 327L693.8 200.9L702.2 204.4L710.4 209.2L718.2 215.2L725.4 222.4L731.8 230.4L737.3 239.1L741.7 248.3L744.9 257.7L746.9 267.2L747.6 276.5z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2.6"/><circle cx="34" cy="34" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="34" y="38.5" font-size="13" text-anchor="middle" fill="#fff" font-weight="700">4</text></svg>
\ No newline at end of file
```
