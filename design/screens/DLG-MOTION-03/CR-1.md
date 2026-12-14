---
id: DLG-MOTION-03.CR-1
target: DLG-MOTION-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 8546461a37bb
to: d7501dd68a3b
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,46 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/motion"
+@Screen(title: "flying toaster — HackCAD", id: "DLG-MOTION-03", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Model", type: "3D print", units: "mm · 0.01", selected: "Linkage", hint: "Type the lengths, or turn the crank to see the motion") tools: {
+  ToolButton("Line"); ToolButton("Rectangle"); ToolButton("Circle"); ToolButton("Slot"); ToolButton("Arc"); ToolButton("Spline"); ToolButton("Dimension"); ToolButton("Constrain"); Separator(); ToolButton("Linkage", checked: true); Separator(); PushButton("Finish sketch")
+} left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Body left") { ProcessChip(process: "print") }
+    TreeWidgetItem("Body right") { ProcessChip(process: "print") }
+    TreeWidgetItem("N20 motor") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Sketch: linkage").selected()
+  }
+  .frame(maxHeight: .infinity)
+} viewport: {
+  ZStack { Viewport(picture: "DLG-MOTION-03/viewport.svg") }.id("E4")
+} right: {
+  VBoxLayout(alignment: .leading, spacing: 12) {
+    HStack(spacing: 8) { Text("Linkage").bold(); Spacer(); Text("Lengths"); Callout(1) }
+    FormLayout {
+      FormRow("Crank:") { LineEdit("crank_r"); Text("6 mm").frame(width: 48) }
+      FormRow("Coupler:") { LineEdit("coupler_l"); Text("30 mm").frame(width: 48) }
+      FormRow("Rocker:") { LineEdit("rocker_l").state(.focused); Text("18 mm").frame(width: 48) }
+      FormRow("Ground:") { LineEdit("ground_l").disabled(); Text("28 mm").frame(width: 48) }
+    }
+    .id("E1")
+    Text("Ground comes from the two pivots").foregroundStyle(.secondary)
+    HStack(spacing: 8) { Text("Check").bold(); Callout(2) }
+    Text("✓ Crank-rocker · crank turns fully · rocker swings 43°").foregroundStyle(.green)
+      .padding(8).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.green).cornerRadius(3).id("E2")
+    Separator()
+    HStack(spacing: 8) { Text("Suggest").bold(); Callout(3) }
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 6) { Label("Swing"); LineEdit("51°").frame(width: 70); PushButton("Suggest") }
+      HStack(spacing: 8) { Text("Rocker 15 mm").bold(); Spacer(); PushButton("Use this") }
+    }
+    .id("E3")
+    Spacer()
+    PanelEnd()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Body"); Step(label: "Shell"); Step(label: "Split"); Step(label: "N20 motor"); Step(label: "Sketch: linkage", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M24 0L24 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M50 0L50 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M76 0L76 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M102 0L102 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M128 0L128 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M154 0L154 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M180 0L180 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M206 0L206 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M232 0L232 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M258 0L258 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M284 0L284 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M310 0L310 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M336 0L336 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M362 0L362 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M388 0L388 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M414 0L414 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M440 0L440 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M466 0L466 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M492 0L492 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M518 0L518 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M544 0L544 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M570 0L570 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M596 0L596 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M622 0L622 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M648 0L648 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M674 0L674 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M700 0L700 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M726 0L726 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M752 0L752 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M778 0L778 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M804 0L804 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M830 0L830 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M856 0L856 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M882 0L882 682" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 6L904 6" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 32L904 32" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 58L904 58" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 84L904 84" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 110L904 110" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 136L904 136" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 162L904 162" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 188L904 188" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 214L904 214" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 240L904 240" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 266L904 266" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 292L904 292" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 318L904 318" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 344L904 344" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 370L904 370" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 396L904 396" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 422L904 422" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 448L904 448" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 474L904 474" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 500L904 500" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 526L904 526" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 552L904 552" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 578L904 578" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 604L904 604" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 630L904 630" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 656L904 656" fill="none" stroke="#e9ecef" stroke-width="1"/><path d="M0 150L800 150" fill="none" stroke="#9aa1a8" stroke-width="1.2"/><text x="24" y="142" fill="#4a5157" font-size="12">Top of body</text><circle cx="330" cy="470" r="78" fill="none" stroke="#9aa1a8" stroke-width="1.2" stroke-dasharray="4 4"/><path d="M330 470L554.1 183.2" fill="none" stroke="#222" stroke-width="1.6" stroke-dasharray="9 5"/><path d="M350.2 394.7L723.1 280.5" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="6 4"/><path d="M554.1 183.2L723.1 280.5" fill="none" stroke="#1f6fd0" stroke-width="4" stroke-dasharray="7 4"/><path d="M330 470L350.2 394.7" fill="none" stroke="#222" stroke-width="3.2"/><path d="M350.2 394.7L735 331.5" fill="none" stroke="#222" stroke-width="3.2"/><path d="M735 331.5L554.1 183.2" fill="none" stroke="#222" stroke-width="3.2"/><circle cx="330" cy="470" r="6" fill="#222" stroke="#222" stroke-width="2"/><circle cx="350.2" cy="394.7" r="6" fill="#fff" stroke="#222" stroke-width="2"/><circle cx="735" cy="331.5" r="6" fill="#fff" stroke="#222" stroke-width="2"/><circle cx="554.1" cy="183.2" r="6" fill="#222" stroke="#222" stroke-width="2"/><circle cx="723.1" cy="280.5" r="5.5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><rect x="382.4" y="434.3" width="83.4" height="23" rx="3" fill="#fff" stroke="none"/><text x="424.1" y="450.3" fill="#222" font-size="13" text-anchor="middle">crank_r = 6</text><rect x="511.5" y="381.1" width="102.3" height="23" rx="3" fill="#fff" stroke="none"/><text x="562.6" y="397.1" fill="#222" font-size="13" text-anchor="middle">coupler_l = 30</text><rect x="522.6" y="277.4" width="96" height="23" rx="3" fill="#fff" stroke="none"/><text x="570.6" y="293.4" fill="#222" font-size="13" text-anchor="middle">rocker_l = 18</text><rect x="320.1" y="286.6" width="96" height="23" rx="3" fill="#fff" stroke="none"/><text x="368.1" y="302.6" fill="#222" font-size="13" text-anchor="middle">ground_l = 28</text><rect x="647.2" y="199.8" width="70.7" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="682.6" y="215.8" fill="#222" font-size="13" text-anchor="middle">rocker 15</text><text x="330" y="504" fill="#4a5157" font-size="12" text-anchor="middle">Motor shaft</text><path d="M350.2 394.7L343.5 393.2L336.8 392.3L330 392L323.2 392.3L316.5 393.2L309.8 394.7L303.3 396.7L297 399.3L291 402.5L285.3 406.1L279.9 410.2L274.8 414.8" fill="none" stroke="#1f6fd0" stroke-width="3"/><path d="M274.8 414.8L270.2 419.9" fill="none" stroke="#1f6fd0" stroke-width="3"/><path d="M268.2 422.1L278.3 417.7L271.7 411.6z" fill="#1f6fd0"/><circle cx="350.2" cy="394.7" r="10" fill="none" stroke="#1f6fd0" stroke-width="2.5"/><circle cx="218" cy="408" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="218" y="412.6" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">4</text><path d="M651.8 411.1L639.5 416" fill="none" stroke="#444" stroke-width="1.3"/><path d="M636.7 417.1L647.7 417.6L644.4 409.2z" fill="#444"/><path d="M639.5 416L651.8 411.1L663.7 405.6L675.4 399.5L686.7 392.7L697.6 385.4L708.2 377.5L718.3 369.1L727.9 360.1L737 350.6L745.7 340.7L753.8 330.3L761.3 319.5L768.2 308.3L774.6 296.7" fill="none" stroke="#444" stroke-width="1.3"/><path d="M768.2 308.3L774.6 296.7" fill="none" stroke="#444" stroke-width="1.3"/><path d="M776 294.1L767.3 300.7L775.1 305.1z" fill="#444"/><rect x="727.3" y="357.1" width="32.9" height="23" rx="3" fill="#fff" stroke="none"/><text x="734.3" y="373.1" fill="#222" font-size="13">43°</text></svg>
\ No newline at end of file
```
