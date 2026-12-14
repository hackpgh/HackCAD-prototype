---
id: SCR-SHELL-07.CR-1
target: SCR-SHELL-07
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 3d05cbdd4231
to: d8f54144c2b8
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,40 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "Gridfinity bins — HackCAD", id: "SCR-SHELL-07", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", saved: "Saved", units: "mm · 0.01", hint: "Drag the arrow, or type an offset") tools: {
+  ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Shell"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Baseplate") { ProcessChip(process: "print") }
+        TreeWidgetItem("Bin 2 × 1") { ProcessChip(process: "print") }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Gridfinity") }
+} viewport: {
+  VStack { Viewport(picture: "SCR-SHELL-07/viewport.svg", cube: "shared/cube-iso.svg") }.id("E2").ref("F-VIEW-3.AC1")
+} right: {
+  Label("Section view").bold()
+  VBoxLayout(spacing: 12) {
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 8) { Label("Plane"); Callout(1) }
+      GridLayout(columns: 2, spacing: 6) { PushButton("Front", checked: true); PushButton("Top"); PushButton("Right"); PushButton("Pick a face") }
+    }
+    .id("E1")
+    HStack(spacing: 8) { Label("Offset"); LineEdit("20.75 mm").state(.focused).id("E3").ref("F-VIEW-3.AC2"); Callout(3) }
+    HStack(spacing: 8) { PushButton("Flip").id("E4"); Callout(4); Spacer() }
+    Spacer()
+    HStack(spacing: 8) { Spacer(); Callout(5); HStack(spacing: 8) { PushButton("Close section"); PushButton("Done", default: true) }.id("E5").ref("F-VIEW-3.AC3") }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Sketch: profile"); Step(label: "Bin body"); Step(label: "Shell 1"); Step(label: "Divider"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1,22 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><defs><pattern id="h" width="9" height="9" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="9" height="9" fill="#9cc3ee"/><path d="M0 0v9" stroke="#2f5f96" stroke-width="2"/></pattern></defs><rect width="904" height="682" fill="#f7f8fa"/>
+<polygon points="274.3,183.0 587.1,363.6 596.0,358.4 283.2,177.9" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="274.3,333.5 587.1,514.1 587.1,363.6 274.3,183.0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="587.1,514.1 596.0,508.9 596.0,358.4 587.1,363.6" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="213.9,365.8 213.9,228.2 283.2,188.2 283.2,325.8" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="356.9,448.3 213.9,365.8 283.2,325.8 426.2,408.3" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="213.9,228.2 205.0,223.0 274.3,183.0 283.2,188.2" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="354.0,481.0 361.4,474.6 430.7,434.6 423.2,441.0" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="365.9,453.5 365.9,333.1 435.1,293.1 435.1,413.5" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="508.9,536.0 365.9,453.5 435.1,413.5 578.1,496.0" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="365.9,333.1 356.9,327.9 426.2,287.9 435.1,293.1" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="510.4,571.3 517.8,554.1 587.1,514.1 579.6,531.3" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="517.8,554.1 517.8,403.6 587.1,363.6 587.1,514.1" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="517.8,403.6 508.9,398.4 578.1,358.4 587.1,363.6" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="212.4,399.3 354.0,481.0 361.4,474.6 368.8,489.6 510.4,571.3 517.8,554.1 517.8,403.6 508.9,398.4 508.9,536.0 365.9,453.5 365.9,333.1 356.9,327.9 356.9,448.3 213.9,365.8 213.9,228.2 205.0,223.0 205.0,373.5" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="212.4,399.3 354.0,481.0 361.4,474.6 368.8,489.6 510.4,571.3 517.8,554.1 517.8,403.6 508.9,398.4 508.9,536.0 365.9,453.5 365.9,333.1 356.9,327.9 356.9,448.3 213.9,365.8 213.9,228.2 205.0,223.0 205.0,373.5" fill="url(#h)" stroke="#3c6ea5" stroke-width="1.8" stroke-linejoin="round" />
+<polygon points="171.5,410.1 551.3,629.4 551.3,379.9 171.5,160.7" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" fill-opacity=".10" stroke-dasharray="8 5"/>
+<path d="M551.3 504.6L488.0 541.2" stroke="#1f6fd0" stroke-width="4"/><polygon points="475.0,548.7 484.0,534.3 492.0,548.1" fill="#1f6fd0"/>
+<circle cx="551.3" cy="504.6" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/>
+<rect x="445" y="568" width="74" height="22" rx="3" fill="#fff"/><text x="482" y="583.5" text-anchor="middle" fill="#222">20.75 mm</text>
+<circle cx="538" cy="579" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="538" y="584" text-anchor="middle" font-size="13" fill="#fff" font-weight="700">2</text>
+</svg>
\ No newline at end of file
```
