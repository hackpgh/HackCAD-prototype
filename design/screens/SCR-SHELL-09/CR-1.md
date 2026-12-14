---
id: SCR-SHELL-09.CR-1
target: SCR-SHELL-09
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 8dcda9dd4fec
to: 08e610160f96
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,45 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "coffee table — HackCAD", id: "SCR-SHELL-09", device: .wide)
+
+AppWindow(type: "Woodworking", saved: "Saved", units: "in · 1/32", selected: "5 parts selected", hint: "Drag a board's grain arrow to turn the grain") tools: {
+  ToolButton("Appearance", checked: true); ToolButton("Cut list"); ToolButton("Lumber order"); ToolButton("Plans"); ToolButton("BOM")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Leg × 4") { ProcessChip(process: "cut") }
+        TreeWidgetItem("Apron × 4") { ProcessChip(process: "cut", on: true) }.selected()
+        TreeWidgetItem("Top") { ProcessChip(process: "cut", on: true) }.selected()
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }
+} viewport: {
+  VStack { Viewport(picture: "SCR-SHELL-09/viewport.svg", cube: "shared/cube-iso.svg") }.id("E3").ref("F-VIEW-6.AC1")
+} right: {
+  Label("Appearance").bold()
+  VBoxLayout(alignment: .leading, spacing: 10) {
+    HStack(spacing: 8) { Label("Applies to"); Text("Top and 4 aprons").bold().id("E2"); Callout(2) }
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 8) { Text("Wood").font(.headline); Callout(1) }
+      HStack(spacing: 4) { Swatch(color: "#75482a", name: "Walnut", current: true); Swatch(color: "#e0c48c", name: "Maple"); Swatch(color: "#c69a5e", name: "Oak") }
+      Text("Metal").font(.headline)
+      HStack(spacing: 4) { Swatch(color: "#c9ced3", name: "Aluminium"); Swatch(color: "#8b9299", name: "Steel"); Swatch(color: "#d1a93f", name: "Brass") }
+      Text("Translucent").font(.headline)
+      HStack(spacing: 4) { Swatch(color: "#dfeef5", name: "PETG translucent", width: 124) }
+      Text("Glowing").font(.headline)
+      HStack(spacing: 4) { Swatch(color: "#ffe9a8", name: "Warm white"); Swatch(color: "#ff6b5e", name: "Red") }
+    }
+    .id("E1")
+    Spacer()
+  }
+  .padding(4).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Top"); Step(label: "Aprons"); Step(label: "Legs"); Step(label: "Mortise and tenon"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1,66 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/>
+<polygon points="287.8,148.3 306.0,158.8 324.1,148.3 306.0,137.8" fill="#ecd7a8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="287.8,316.3 306.0,326.8 306.0,158.8 287.8,148.3" fill="#e0c48c" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="306.0,326.8 324.1,316.3 324.1,148.3 306.0,158.8" fill="#cfae70" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="611.5,335.2 629.7,345.7 647.9,335.2 629.7,324.7" fill="#ecd7a8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="611.5,503.2 629.7,513.7 629.7,345.7 611.5,335.2" fill="#e0c48c" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="629.7,513.7 647.9,503.2 647.9,335.2 629.7,345.7" fill="#cfae70" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="116.8,247.0 135.0,257.5 153.2,247.0 135.0,236.5" fill="#ecd7a8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="116.8,415.0 135.0,425.5 135.0,257.5 116.8,247.0" fill="#e0c48c" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="135.0,425.5 153.2,415.0 153.2,247.0 135.0,257.5" fill="#cfae70" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="313.2,154.6 618.8,331.0 626.0,326.8 320.5,150.4" fill="#8a5a37" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="313.2,188.2 618.8,364.6 618.8,331.0 313.2,154.6" fill="#75482a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="618.8,364.6 626.0,360.4 626.0,326.8 618.8,331.0" fill="#5f3a21" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="138.6,255.4 444.2,431.8 451.4,427.6 145.9,251.2" fill="#8a5a37" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="138.6,289.0 444.2,465.4 444.2,431.8 138.6,255.4" fill="#75482a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="444.2,465.4 451.4,461.2 451.4,427.6 444.2,431.8" fill="#5f3a21" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="466.0,427.6 473.3,431.8 626.0,343.6 618.8,339.4" fill="#8a5a37" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="466.0,461.2 473.3,465.4 473.3,431.8 466.0,427.6" fill="#75482a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="473.3,465.4 626.0,377.2 626.0,343.6 473.3,431.8" fill="#5f3a21" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="440.5,433.9 458.7,444.4 476.9,433.9 458.7,423.4" fill="#ecd7a8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="440.5,601.9 458.7,612.4 458.7,444.4 440.5,433.9" fill="#e0c48c" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="458.7,612.4 476.9,601.9 476.9,433.9 458.7,444.4" fill="#cfae70" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="138.6,289.0 444.2,465.4 444.2,431.8 138.6,255.4" fill="none" stroke="#1f6fd0" stroke-width="2.4" stroke-linejoin="round" />
+<polygon points="473.3,465.4 626.0,377.2 626.0,343.6 473.3,431.8" fill="none" stroke="#1f6fd0" stroke-width="2.4" stroke-linejoin="round" />
+<polygon points="440.5,433.9 458.7,444.4 476.9,433.9 458.7,423.4" fill="#ecd7a8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="440.5,601.9 458.7,612.4 458.7,444.4 440.5,433.9" fill="#e0c48c" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="458.7,612.4 476.9,601.9 476.9,433.9 458.7,444.4" fill="#cfae70" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="253.2,143.1 616.9,353.1 669.7,322.6 306.0,112.6" fill="#8a5a37" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="253.2,155.6 616.9,365.6 616.9,353.1 253.2,143.1" fill="#75482a" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="616.9,365.6 669.7,335.2 669.7,322.6 616.9,353.1" fill="#5f3a21" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polyline points="278.3,145.4 603.8,331.2" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="299.8,145.6 625.7,335.4" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="295.8,131.1 621.3,316.9" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="317.2,131.3 643.1,321.1" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polygon points="200.5,173.5 564.2,383.5 616.9,353.1 253.2,143.1" fill="#8a5a37" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="200.5,186.1 564.2,396.1 564.2,383.5 200.5,173.5" fill="#75482a" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="564.2,396.1 616.9,365.6 616.9,353.1 564.2,383.5" fill="#5f3a21" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polyline points="225.6,175.8 551.1,361.7" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="247.0,176.0 572.9,365.9" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="243.0,161.5 568.6,347.4" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="264.5,161.7 590.4,351.6" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polygon points="147.7,203.9 511.5,413.9 564.2,383.5 200.5,173.5" fill="#8a5a37" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="147.7,216.5 511.5,426.6 511.5,413.9 147.7,203.9" fill="#75482a" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="511.5,426.6 564.2,396.1 564.2,383.5 511.5,413.9" fill="#5f3a21" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polyline points="172.8,206.3 498.4,392.1" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="194.3,206.5 520.2,396.3" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="190.3,192.0 515.8,377.8" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="211.8,192.2 537.6,382.0" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polygon points="95.0,234.4 458.7,444.4 511.5,413.9 147.7,203.9" fill="#8a5a37" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="95.0,247.0 458.7,457.0 458.7,444.4 95.0,234.4" fill="#75482a" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="458.7,457.0 511.5,426.6 511.5,413.9 458.7,444.4" fill="#5f3a21" stroke="#4a2c18" stroke-width="1.3" stroke-linejoin="round" />
+<polyline points="120.1,236.7 445.6,422.6" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="141.6,236.9 467.4,426.8" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="137.6,222.4 463.1,408.3" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="159.0,222.6 484.9,412.5" fill="none" stroke="#6b4226" stroke-width="0.8" stroke-linejoin="round" opacity=".8"/>
+<polyline points="95.0,247.0 95.0,234.4 306.0,112.6 669.7,322.6 669.7,335.2 458.7,457.0 95.0,247.0" fill="none" stroke="#1f6fd0" stroke-width="3" stroke-linejoin="round" />
+<polyline points="95.0,234.4 458.7,444.4 669.7,322.6" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-linejoin="round" />
+<polyline points="458.7,444.4 458.7,457.0" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-linejoin="round" />
+<path d="M356.0 293.7L465.1 356.7" stroke="#fff" stroke-width="8"/><polygon points="478.1,364.2 461.1,363.7 469.1,349.8" fill="#fff"/>
+<path d="M356.0 293.7L246.9 230.7" stroke="#fff" stroke-width="8"/><polygon points="233.9,223.2 250.8,223.8 242.9,237.7" fill="#fff"/>
+<path d="M356.0 293.7L465.1 356.7" stroke="#1f6fd0" stroke-width="4"/><polygon points="478.1,364.2 461.1,363.7 469.1,349.8" fill="#1f6fd0"/>
+<path d="M356.0 293.7L246.9 230.7" stroke="#1f6fd0" stroke-width="4"/><polygon points="233.9,223.2 250.8,223.8 242.9,237.7" fill="#1f6fd0"/>
+<circle cx="457.4" cy="352.3" r="6" fill="#fff" stroke="#1f6fd0" stroke-width="2"/>
+<circle cx="254.5" cy="235.1" r="6" fill="#fff" stroke="#1f6fd0" stroke-width="2"/>
+<circle cx="382" cy="272" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="382" y="277" text-anchor="middle" font-size="13" fill="#fff" font-weight="700">3</text>
+</svg>
\ No newline at end of file
```
