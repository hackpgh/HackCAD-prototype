---
id: DLG-MOTION-02.CR-1
target: DLG-MOTION-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: b1fc59fb202f
to: 153426b76f81
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,66 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/motion"
+@Screen(title: "camera slider — HackCAD", id: "DLG-MOTION-02", device: .fit, chrome: "none")
+
+VStack(alignment: .leading, spacing: 14) {
+  Titled(title: "camera slider") {
+    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Belt 1,370 mm", hint: "Click the pulley, then the idler, then where the belt clamps") tools: {
+      AssemblyTools(on: "Links ▾")
+    } left: {
+      Label("Assembly tree")
+      TreeWidget {
+        TreeWidgetItem("Rail") { ProcessChip(process: "cut") }
+        TreeWidgetItem("End plate × 2") { ProcessChip(process: "print") }
+        TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
+        TreeWidgetItem("NEMA 17") { ProcessChip(process: "bought") }
+        TreeWidgetItem("GT2 pulley 20T") { ProcessChip(process: "bought") }
+        TreeWidgetItem("GT2 idler") { ProcessChip(process: "bought") }
+      }
+      .frame(maxHeight: .infinity)
+      Label("Joints")
+      VStack(alignment: .leading, spacing: 2) {
+        JointRow(mark: "slider", name: "Carriage on Rail", detail: "Slider · 0 to 500 mm")
+        JointRow(mark: "fixed", name: "NEMA 17 to End plate", detail: "Fixed")
+      }
+      .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
+    } viewport: {
+      Viewport(picture: "DLG-MOTION-02/viewport.svg")
+    } right: {
+      VBoxLayout(alignment: .leading, spacing: 12) {
+        HStack(spacing: 8) { Text("Belt drive").bold(); Callout(1) }
+        FormLayout {
+          FormRow("Pulley:") { LineEdit("GT2 pulley 20T") }
+          FormRow("Idler:") { LineEdit("GT2 idler") }
+          FormRow("Clamp on:") { LineEdit("Carriage") }
+        }
+        .id("E1")
+        HStack(spacing: 6) { Label("Belt"); ComboBox(items: ["Open belt with clamp", "Closed loop"], currentText: "Open belt with clamp").frame(width: 170).id("E2"); Callout(2) }
+        Separator()
+        HStack(spacing: 6) { Label("Ratio").frame(width: 50); Text("40 mm per motor turn").bold().id("E3"); Callout(3) }
+        HStack(spacing: 6) {
+          Label("Length").frame(width: 50)
+          VStack(alignment: .leading, spacing: 4) { Text("Loop 1,370 mm"); Text("Buy 1,450 mm").bold() }.id("E4")
+          Callout(4)
+        }
+        Separator()
+        HStack(spacing: 8) { Text("For the firmware").bold(); Callout(5) }
+        VStack(alignment: .leading, spacing: 6) {
+          Text("80 steps per mm").bold()
+          HStack(spacing: 6) { Label("Microstepping"); ComboBox(items: ["1/8", "1/16", "1/32"], currentText: "1/16").frame(width: 80) }
+        }
+        .id("E5")
+        Spacer()
+        PanelEnd()
+      }
+      .padding(6).frame(maxHeight: .infinity)
+    } history: {
+      Step(label: "Carriage"); Step(label: "Wheels"); Step(label: "Slider: Carriage"); Step(label: "Belt drive · preview", state: "active"); RollbackBar()
+    }
+  }
+  OtherState(when: "With a closed loop", width: 460) {
+    HStack(spacing: 8) { Label("Belt").frame(width: 50); ComboBox(items: ["Open belt with clamp", "Closed loop"], currentText: "Closed loop").frame(width: 170) }
+    HStack(spacing: 8) { HStack(spacing: 8) { Text("Move the idler 2.0 mm away from the motor"); PushButton("Move it") }.id("E6"); Callout(6) }
+  }
+}
+.padding(4)
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><rect x="150" y="340" width="600" height="40" rx="0" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3"/><path d="M150 360L750 360" fill="none" stroke="#8b939b" stroke-width="3"/><rect x="142" y="274" width="8" height="124" rx="0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><rect x="750" y="274" width="8" height="124" rx="0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><rect x="97" y="275" width="42" height="42" rx="0" fill="#aab2ba" stroke="#6b7278" stroke-width="1.3"/><rect x="758" y="276" width="46" height="40" rx="0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><rect x="360" y="315" width="110" height="115" rx="0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><rect x="395" y="298" width="40" height="17" rx="0" fill="#9cc3ee" stroke="#1f6fd0" stroke-width="2"/><circle cx="375" cy="394" r="4" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><circle cx="375" cy="326" r="4" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><circle cx="455" cy="394" r="4" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><circle cx="455" cy="326" r="4" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M118.0 289.6H782.0a6.4 6.4 0 0 1 0 12.8H118.0a6.4 6.4 0 0 1 0 -12.8z" fill="none" stroke="#1f6fd0" stroke-width="3.4" stroke-dasharray="9 3"/><circle cx="118" cy="296" r="4.6" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="782" cy="296" r="4.6" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M118 286L118 238" fill="none" stroke="#444" stroke-width="1"/><rect x="92.1" y="216" width="51.8" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="118" y="232" fill="#222" font-size="13" text-anchor="middle">Pulley</text><path d="M415 286L415 238" fill="none" stroke="#444" stroke-width="1"/><rect x="382.8" y="216" width="64.4" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="415" y="232" fill="#222" font-size="13" text-anchor="middle">Clamp on</text><path d="M782 286L782 238" fill="none" stroke="#444" stroke-width="1"/><rect x="759.2" y="216" width="45.5" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="782" y="232" fill="#222" font-size="13" text-anchor="middle">Idler</text><path d="M118 480L782 480" fill="none" stroke="#444" stroke-width="1.2"/><path d="M785 480L775 475.5L775 484.5z" fill="#444"/><path d="M115 480L125 484.5L125 475.5z" fill="#444"/><rect x="373.6" y="469" width="152.7" height="23" rx="3" fill="#fff" stroke="none"/><text x="450" y="485" fill="#222" font-size="13" text-anchor="middle">664 mm between centres</text><path d="M118 320L118 487" fill="none" stroke="#9aa1a8" stroke-width="1"/><path d="M782 320L782 487" fill="none" stroke="#9aa1a8" stroke-width="1"/></svg>
\ No newline at end of file
```
