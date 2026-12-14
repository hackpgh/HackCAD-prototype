---
id: SCR-ASM-01.CR-1
target: SCR-ASM-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 4ed2be35e954
to: 75dff57e3aab
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,68 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/motion"
+@Screen(title: "cast side plate — HackCAD", id: "SCR-ASM-01", device: .fit, chrome: "none")
+
+VStack(alignment: .leading, spacing: 14) {
+  Titled(title: "cast side plate") {
+    AppWindow(tab: "Assembly", type: "Machining", units: "mm · 0.01", selected: "NEMA 17", hint: "Press Enter to join the motor here, or Tab for the next suggestion") tools: {
+      HStack(spacing: 4) { AssemblyTools(on: "Insert") }.id("E1"); Callout(1)
+    } left: {
+      HBoxLayout { Callout(6); Label("Show") ; Spacer(); Label("Showing 12 of 31").foregroundStyle(.secondary) }
+      VStack(alignment: .leading, spacing: 4) {
+        HStack(spacing: 4) { PushButton("bought", checked: true); PushButton("CNC", checked: true); PushButton("cut"); PushButton("cast") }
+      }
+      .id("E6")
+      HBoxLayout { Callout(2); Label("Assembly tree") }
+      TreeWidget {
+        TreeWidgetItem("Gantry · 24 parts", hasChildren: true)
+        TreeWidgetItem("Y rail × 2") { ProcessChip(process: "bought") }
+        TreeWidgetItem("Lead screw × 2") { ProcessChip(process: "bought") }
+        TreeWidgetItem("Motor bracket × 2") { ProcessChip(process: "CNC") }
+        TreeWidgetItem("NEMA 17") { ProcessChip(process: "bought") }
+      }
+      .id("E2").frame(maxHeight: .infinity)
+      HBoxLayout { Callout(3); Label("Joints") }
+      VStack(alignment: .leading, spacing: 2) {
+        JointRow(mark: "slider", name: "Gantry on Y rail", detail: "Slider · 0 to 300 mm")
+        JointRow(mark: "fixed", name: "Motor bracket to Y rail", detail: "Fixed", auto: true)
+        JointRow(mark: "fixed", name: "NEMA 17 to Motor bracket", detail: "Fixed")
+      }
+      .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator).id("E3")
+    } viewport: {
+      ZStack(alignment: .bottomTrailing) {
+        ZStack { ZStack { Viewport(picture: "SCR-ASM-01/viewport.svg", cube: "shared/cube-iso.svg") }.id("E4") }.id("E5")
+        HStack(spacing: 6) {
+          Callout(8)
+          VStack(alignment: .leading, spacing: 3) {
+            Text("6 placed · 2 free").bold().id("E8")
+            Text("Simplified: Gantry").foregroundStyle(.secondary)
+          }
+          .padding(8).background(.surface).border(.separator).cornerRadius(4)
+        }
+        .padding(12)
+      }
+    } right: {
+      Label("Properties")
+      VBoxLayout(spacing: 10) {
+        HStack { Text("NEMA 17").bold(); Spacer(); ProcessChip(process: "bought") }
+        FormLayout {
+          FormRow("Insert as:") { ComboBox(items: ["Reference", "Part", "Footprint"], currentText: "Footprint") }
+        }
+        Text("Footprint: cuts its holes into the part it sits on").foregroundStyle(.secondary)
+        Spacer()
+        PanelEnd()
+      }
+      .padding(6).frame(maxHeight: .infinity)
+    } history: {
+      Step(label: "Y rails"); Step(label: "Gantry"); Step(label: "Slider: Gantry"); Step(label: "NEMA 17 · preview", state: "active"); RollbackBar()
+    }
+  }
+  OtherState(when: "In the Model workspace, with a part selected", width: 420) {
+    HStack(spacing: 10) {
+      Text("Side plate").bold(); ProcessChip(process: "cast"); Spacer()
+      PushButton("Make it move").id("E7"); Callout(7)
+    }
+  }
+}
+.padding(4)
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M100 470L135.3 479.6L135.3 416.5L100 407z" fill="#c5c9ce" stroke="#6b7278" stroke-width="1.3"/><path d="M135.3 479.6L451.5 222.5L451.5 159.4L135.3 416.5z" fill="#adb1b6" stroke="#6b7278" stroke-width="1.3"/><path d="M100 407L135.3 416.5L451.5 159.4L416.2 149.8z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3"/><path d="M276 449.6L286.6 452.4L286.6 441.6L276 438.8z" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 4"/><path d="M286.6 452.4L470.2 303.1L470.2 292.3L286.6 441.6z" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 4"/><path d="M276 438.8L286.6 441.6L470.2 292.3L459.6 289.5z" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 4"/><path d="M337.9 466.3L348.5 469.2L348.5 458.4L337.9 455.5z" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 4"/><path d="M348.5 469.2L532.1 319.9L532.1 309.1L348.5 458.4z" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 4"/><path d="M337.9 455.5L348.5 458.4L532.1 309.1L521.5 306.2z" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 4"/><rect x="385.5" y="435" width="38.2" height="22.5" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="392.5" y="450.5" fill="#1f6fd0" font-size="12.5">free</text><rect x="267.6" y="452.2" width="38.2" height="22.5" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="274.6" y="467.7" fill="#1f6fd0" font-size="12.5">free</text><path d="M479.8 573L515.2 582.5L515.2 519.5L479.8 509.9z" fill="#c5c9ce" stroke="#6b7278" stroke-width="1.3"/><path d="M515.2 582.5L831.4 325.4L831.4 262.4L515.2 519.5z" fill="#adb1b6" stroke="#6b7278" stroke-width="1.3"/><path d="M479.8 509.9L515.2 519.5L831.4 262.4L796 252.8z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3"/><path d="M240.8 284.8L290.3 298.2L290.3 181.1L240.8 167.7z" fill="#d4d7db" stroke="#8b939b" stroke-width="1.3"/><path d="M290.3 298.2L351.5 248.4L351.5 131.3L290.3 181.1z" fill="#babec1" stroke="#8b939b" stroke-width="1.3"/><path d="M240.8 167.7L290.3 181.1L351.5 131.3L302 117.9z" fill="#e4e8ec" stroke="#8b939b" stroke-width="1.3"/><path d="M305.6 222.7L636 312.2L636 261.8L305.6 172.3z" fill="#d4d7db" stroke="#8b939b" stroke-width="1.3"/><path d="M636 312.2L666.6 287.4L666.6 236.9L636 261.8z" fill="#babec1" stroke="#8b939b" stroke-width="1.3"/><path d="M305.6 172.3L636 261.8L666.6 236.9L336.2 147.4z" fill="#e4e8ec" stroke="#8b939b" stroke-width="1.3"/><path d="M620.7 387.7L670.1 401.1L670.1 284.1L620.7 270.7z" fill="#d4d7db" stroke="#8b939b" stroke-width="1.3"/><path d="M670.1 401.1L731.3 351.4L731.3 234.3L670.1 284.1z" fill="#babec1" stroke="#8b939b" stroke-width="1.3"/><path d="M620.7 270.7L670.1 284.1L731.3 234.3L681.9 220.9z" fill="#e4e8ec" stroke="#8b939b" stroke-width="1.3"/><circle cx="470.8" cy="155" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="470.8" y="159.6" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">4</text><path d="M470.8 169L470.8 195" fill="none" stroke="#e8590c" stroke-width="1.5"/><path d="M88.6 473.5L134.5 486L134.5 399.5L88.6 387.1z" fill="#9ea5ac" stroke="#6b7278" stroke-width="1.3"/><path d="M134.5 486L140.6 481L140.6 394.6L134.5 399.5z" fill="#8b9198" stroke="#6b7278" stroke-width="1.3"/><path d="M88.6 387.1L134.5 399.5L140.6 394.6L94.7 382.1z" fill="#aab2ba" stroke="#6b7278" stroke-width="1.3"/><path d="M468.4 576.5L514.4 588.9L514.4 502.5L468.4 490z" fill="#9ea5ac" stroke="#6b7278" stroke-width="1.3"/><path d="M514.4 588.9L520.5 584L520.5 497.5L514.4 502.5z" fill="#8b9198" stroke="#6b7278" stroke-width="1.3"/><path d="M468.4 490L514.4 502.5L520.5 497.5L474.5 485.1z" fill="#aab2ba" stroke="#6b7278" stroke-width="1.3"/><path d="M449.5 574.1L488.4 584.6L488.4 545L449.5 534.5z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M488.4 584.6L510.8 566.4L510.8 526.7L488.4 545z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M449.5 534.5L488.4 545L510.8 526.7L472 516.2z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M459.2 560.8L459.6 558.7L460.6 557.1L464.2 554.2L465.9 553.2L467.9 553L470 553.6L472 554.9L473.7 556.8L474.8 559L475.1 561.2L474.8 563.3L473.7 564.9L470.1 567.8L468.5 568.7L466.4 568.9L464.3 568.4L462.3 567.1L460.6 565.2L459.6 563z" fill="#a0a4a8" stroke="#6b7278" stroke-width="1.3"/><path d="M471.6 564.1L471.2 561.9L470.1 559.7L468.5 557.8L466.4 556.5L464.3 555.9L462.3 556.1L460.6 557.1L459.6 558.7L459.2 560.8L459.6 563L460.6 565.2L462.3 567.1L464.3 568.4L466.4 568.9L468.5 568.7L470.1 567.8L471.2 566.2z" fill="#c9ced3" stroke="#6b7278" stroke-width="1.3"/><path d="M69.7 471.1L108.5 481.7L108.5 442L69.7 431.5z" fill="#83acdb" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="6 3" fill-opacity="0.6"/><path d="M108.5 481.7L131 463.4L131 423.8L108.5 442z" fill="#7397c1" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="6 3" fill-opacity="0.6"/><path d="M69.7 431.5L108.5 442L131 423.8L92.1 413.3z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="6 3" fill-opacity="0.6"/><path d="M78.4 454.8L78.7 452.3L79.7 450.2L81.2 448.6L82.2 447.7L84.2 446.7L86.6 446.3L89.1 446.7L91.6 447.7L94 449.3L96 451.4L97.5 453.9L98.5 456.6L98.8 459.2L98.5 461.7L97.5 463.8L96 465.4L95 466.3L93 467.3L90.6 467.7L88.1 467.3L85.6 466.3L83.2 464.7L81.2 462.6L79.7 460.1L78.7 457.4z" fill="#7094bc" stroke="#1f6fd0" stroke-width="1.6" stroke-dasharray="4 2" fill-opacity="0.6"/><path d="M97.8 460L97.5 457.4L96.5 454.7L95 452.3L92.9 450.2L90.6 448.5L88.1 447.5L85.6 447.2L83.2 447.5L81.2 448.5L79.7 450.2L78.7 452.3L78.4 454.8L78.7 457.4L79.7 460.1L81.2 462.6L83.2 464.7L85.6 466.3L88.1 467.3L90.6 467.7L92.9 467.3L95 466.3L96.5 464.6L97.5 462.5z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6" stroke-dasharray="4 2" fill-opacity="0.6"/><path d="M51.4 487.3L87.1 458.2" fill="none" stroke="#1f6fd0" stroke-width="1.3" stroke-dasharray="9 3 2 3"/><rect x="33" y="604" width="259.9" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="40" y="620" fill="#222" font-size="13">Enter to accept · Tab for next (1 of 4)</text><circle cx="314" cy="616" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="314" y="620.6" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">5</text><path d="M85.1 500.4L110 600" fill="none" stroke="#1f6fd0" stroke-width="1.3"/></svg>
\ No newline at end of file
```
