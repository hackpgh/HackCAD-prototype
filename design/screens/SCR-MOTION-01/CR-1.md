---
id: SCR-MOTION-01.CR-1
target: SCR-MOTION-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 476a6493fe84
to: d128bbb7cb4e
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,86 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/motion"
+@Screen(title: "flying toaster — HackCAD", id: "SCR-MOTION-01", device: .fit, chrome: "none")
+
+VStack(alignment: .leading, spacing: 14) {
+  Titled(title: "flying toaster") {
+    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Rocker at −6°", hint: "Drag the scrubber to move the model to any moment") tools: {
+      AssemblyTools(on: "Motion")
+    } left: {
+      Label("Assembly tree")
+      TreeWidget {
+        TreeWidgetItem("Body left") { ProcessChip(process: "print") }
+        TreeWidgetItem("Body right") { ProcessChip(process: "print") }
+        TreeWidgetItem("N20 motor") { ProcessChip(process: "bought") }
+        TreeWidgetItem("Wing mechanism", expanded: true) {
+          TreeWidgetItem("Crank") { ProcessChip(process: "print") }
+          TreeWidgetItem("Coupler") { ProcessChip(process: "print") }
+          TreeWidgetItem("Rocker") { ProcessChip(process: "print") }
+        }
+      }
+      .frame(maxHeight: .infinity)
+      Label("Joints")
+      VStack(alignment: .leading, spacing: 2) {
+        JointRow(mark: "revolute", name: "Crank on N20 motor", detail: "Revolute · Drive 60 rpm")
+        JointRow(mark: "revolute", name: "Coupler on Crank", detail: "Revolute · No limit")
+        JointRow(mark: "revolute", name: "Rocker on Coupler", detail: "Revolute · No limit")
+        JointRow(mark: "revolute", name: "Rocker on Body right", detail: "Revolute · No limit", selected: true)
+      }
+      .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
+    } viewport: {
+      ZStack(alignment: .bottom) {
+        Viewport(picture: "SCR-MOTION-01/viewport.svg", cube: "shared/cube-iso.svg")
+        VStack(alignment: .leading, spacing: 6) {
+          HStack(spacing: 8) {
+            Label("Plot"); ComboBox(items: ["Rocker angle", "Crank angle"], currentText: "Rocker angle").frame(width: 150); Callout(3)
+            Spacer()
+            Text("lowest −21° · highest 22°,"); Text("swings 43°").bold()
+          }
+          VStack(spacing: 0) { Image("SCR-MOTION-01/plot.svg").resizable().frame(width: 868, height: 231) }.id("E4")
+          HStack(spacing: 8) { Callout(4); Text("Scrubber").font(.caption).foregroundStyle(.secondary) }
+        }
+        .padding(8).frame(width: 888).background(.surface).border(.separator).cornerRadius(4).id("E3").padding(.bottom, 8)
+      }
+    } right: {
+      VBoxLayout(alignment: .leading, spacing: 11) {
+        HStack(spacing: 8) { Text("Motion").bold(); Spacer(); Text("Quick tests"); Callout(1) }
+        VStack(spacing: 5) {
+          PushButton("Test full travel").frame(maxWidth: .infinity)
+          PushButton("One turn of motor", checked: true).frame(maxWidth: .infinity)
+          PushButton("Press buttons").frame(maxWidth: .infinity)
+        }
+        .frame(width: 256).id("E1")
+        HStack(spacing: 6) {
+          HStack(spacing: 6) { PushButton("▶ Play", default: true); PushButton("Pause"); ComboBox(items: ["0.25×", "0.5×", "1×", "2×", "4×"], currentText: "1×").frame(width: 66) }.id("E2"); Callout(2)
+        }
+        Separator()
+        HStack(spacing: 6) {
+          VStack(alignment: .leading, spacing: 6) { CheckBox("Collision check", checked: true); CheckBox("Include reference parts", checked: true) }.id("E5"); Callout(5)
+        }
+        Separator()
+        HStack(spacing: 8) { Text("Results").bold(); Callout(6) }
+        VStack(alignment: .leading, spacing: 7) {
+          Text("✓ No collisions").bold().foregroundStyle(.green)
+          Text("Tight clearances").foregroundStyle(.secondary)
+          Text("Coupler is 0.8 mm from Body at 0.42 s")
+        }
+        .padding(8).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.separator).cornerRadius(3).id("E6")
+        HStack(spacing: 8) { Text("Custom").bold(); Callout(7) }
+        TableWidget(columns: ["Time", "Crank", "Rocker"], rows: [["0 s", "0°", "18°"], ["0.5 s", "180°", "−17°"], ["1 s", "360°", "18°"]]).id("E7")
+        Spacer()
+      }
+      .padding(6).frame(maxHeight: .infinity)
+    } history: {
+      Step(label: "Make links"); Step(label: "Joints"); Step(label: "Drive: N20 motor"); Step(label: "Wing"); Step(label: "Motion study", state: "active"); RollbackBar()
+    }
+  }
+  OtherState(when: "Out of date: the parameter rocker_l was changed after the run", width: 664) {
+    HStack(spacing: 8) {
+      Label("Plot"); ComboBox(items: ["Rocker angle"], currentText: "Rocker angle").frame(width: 150); Spacer()
+      PushButton("Run again", default: true).id("E8"); Callout(8)
+    }
+    Image("SCR-MOTION-01/plot-old.svg").resizable().frame(width: 640, height: 170)
+  }
+}
+.padding(4)
--- /dev/null
+++ b/plot-old.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 170" width="640" height="170" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="640" height="170" fill="#ffffff"/><path d="M48 118L620 118" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="122" fill="#4a5157" font-size="12" text-anchor="end">−30°</text><path d="M48 92.5L620 92.5" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="96.5" fill="#4a5157" font-size="12" text-anchor="end">−15°</text><path d="M48 67L620 67" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="71" fill="#4a5157" font-size="12" text-anchor="end">0°</text><path d="M48 41.5L620 41.5" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="45.5" fill="#4a5157" font-size="12" text-anchor="end">15°</text><path d="M48 16L620 16" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="20" fill="#4a5157" font-size="12" text-anchor="end">30°</text><path d="M48 37.2L54.4 39.2L60.7 41.3L67.1 43.7L73.4 46.2L79.8 48.8L86.1 51.5L92.5 54.3L98.8 57.2L105.2 60.1L111.6 62.9L117.9 65.8L124.3 68.6L130.6 71.3L137 74L143.3 76.6L149.7 79.1L156 81.4L162.4 83.7L168.8 85.8L175.1 87.9L181.5 89.8L187.8 91.5L194.2 93.2L200.5 94.7L206.9 96.1L213.2 97.3L219.6 98.5L226 99.4L232.3 100.3L238.7 101L245 101.6L251.4 102.1L257.7 102.4L264.1 102.6L270.4 102.7L276.8 102.7L283.2 102.5L289.5 102.2L295.9 101.7L302.2 101.2L308.6 100.5L314.9 99.7L321.3 98.8L327.6 97.8L334 96.6L340.4 95.4L346.7 94L353.1 92.5L359.4 91L365.8 89.3L372.1 87.6L378.5 85.7L384.8 83.8L391.2 81.8L397.6 79.8L403.9 77.6L410.3 75.5L416.6 73.2L423 71L429.3 68.7L435.7 66.3L442 64L448.4 61.7L454.8 59.3L461.1 57L467.5 54.7L473.8 52.4L480.2 50.1L486.5 48L492.9 45.8L499.2 43.8L505.6 41.8L512 40L518.3 38.3L524.7 36.7L531 35.2L537.4 33.9L543.7 32.8L550.1 31.8L556.4 31.1L562.8 30.6L569.2 30.3L575.5 30.3L581.9 30.5L588.2 31L594.6 31.7L600.9 32.7L607.3 34L613.6 35.5L620 37.2" fill="none" stroke="#a0a6ac" stroke-width="2.4" stroke-dasharray="6 4"/><circle cx="573.9" cy="30.3" r="3.5" fill="#fff" stroke="#a0a6ac" stroke-width="2"/><text x="573.9" y="50.3" fill="#7a8087" font-size="12" text-anchor="middle">highest 22°</text><circle cx="270.4" cy="102.7" r="3.5" fill="#fff" stroke="#a0a6ac" stroke-width="2"/><text x="270.4" y="92.7" fill="#7a8087" font-size="12" text-anchor="middle">lowest −21°</text><rect x="48" y="133.5" width="572" height="5" rx="2.5" fill="#d9dde1" stroke="#b9c0c7" stroke-width="1"/><circle cx="143.3" cy="136" r="8" fill="#eceeef" stroke="#a0a6ac" stroke-width="2.2"/><text x="48" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0 s</text><text x="191" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0.25 s</text><text x="334" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0.5 s</text><text x="477" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0.75 s</text><text x="620" y="158" fill="#4a5157" font-size="12" text-anchor="middle">1 s</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/plot.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 872 232" width="872" height="232" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="872" height="232" fill="#ffffff"/><path d="M48 180L852 180" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="184" fill="#4a5157" font-size="12" text-anchor="end">−30°</text><path d="M48 139L852 139" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="143" fill="#4a5157" font-size="12" text-anchor="end">−15°</text><path d="M48 98L852 98" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="102" fill="#4a5157" font-size="12" text-anchor="end">0°</text><path d="M48 57L852 57" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="61" fill="#4a5157" font-size="12" text-anchor="end">15°</text><path d="M48 16L852 16" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="20" fill="#4a5157" font-size="12" text-anchor="end">30°</text><path d="M48 50.1L56.9 53.3L65.9 56.7L74.8 60.5L83.7 64.5L92.7 68.8L101.6 73.1L110.5 77.6L119.5 82.2L128.4 86.8L137.3 91.5L146.3 96L155.2 100.5L164.1 104.9L173.1 109.2L182 113.4L190.9 117.4L199.9 121.2L208.8 124.9L217.7 128.3L226.7 131.6L235.6 134.6L244.5 137.5L253.5 140.1L262.4 142.5L271.3 144.8L280.3 146.8L289.2 148.6L298.1 150.2L307.1 151.5L316 152.7L324.9 153.7L333.9 154.4L342.8 154.9L351.7 155.3L360.7 155.4L369.6 155.3L378.5 155L387.5 154.6L396.4 153.9L405.3 153L414.3 151.9L423.2 150.6L432.1 149.1L441.1 147.5L450 145.6L458.9 143.6L467.9 141.4L476.8 139.1L485.7 136.6L494.7 133.9L503.6 131.1L512.5 128.1L521.5 125L530.4 121.8L539.3 118.5L548.3 115.1L557.2 111.6L566.1 108L575.1 104.4L584 100.7L592.9 97L601.9 93.2L610.8 89.4L619.7 85.6L628.7 81.9L637.6 78.2L646.5 74.5L655.5 70.9L664.4 67.4L673.3 64L682.3 60.7L691.2 57.5L700.1 54.6L709.1 51.8L718 49.2L726.9 46.9L735.9 44.8L744.8 43L753.7 41.5L762.7 40.3L771.6 39.5L780.5 39L789.5 39L798.4 39.3L807.3 40.1L816.3 41.3L825.2 42.9L834.1 44.9L843.1 47.3L852 50.1" fill="none" stroke="#1f6fd0" stroke-width="2.4"/><circle cx="787.2" cy="39" r="3.5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><text x="787.2" y="59" fill="#4a5157" font-size="12" text-anchor="middle">highest 22°</text><circle cx="360.7" cy="155.4" r="3.5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><text x="360.7" y="145.4" fill="#4a5157" font-size="12" text-anchor="middle">lowest −21°</text><path d="M182 12L182 198" fill="none" stroke="#222" stroke-width="1.4"/><circle cx="182" cy="113.4" r="4.5" fill="#1f6fd0" stroke="#fff" stroke-width="1.5"/><rect x="48" y="195.5" width="804" height="5" rx="2.5" fill="#d9dde1" stroke="#b9c0c7" stroke-width="1"/><rect x="48" y="195.5" width="134" height="5" rx="2.5" fill="#1f6fd0" stroke="none" stroke-width="0"/><circle cx="182" cy="198" r="8" fill="#fff" stroke="#1f6fd0" stroke-width="2.2"/><text x="48" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0 s</text><text x="249" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0.25 s</text><text x="450" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0.5 s</text><text x="651" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0.75 s</text><text x="852" y="220" fill="#4a5157" font-size="12" text-anchor="middle">1 s</text><rect x="189" y="8.5" width="86.8" height="22.5" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="196" y="24" fill="#222" font-size="12.5">0.17 s · −6°</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M300 140.3L300.9 131.8L303.7 124.5L308.1 118.7L313.8 115L433.4 66.2L440 64.8L447.1 65.7L589.6 106.6L596.8 109.8L603.4 115.1L609.1 122.1L613.5 130.3L616.3 139.3L617.2 148.3L617.2 278L497.6 326.7L300 270z" fill="#dfe4e8" stroke="#6b7278" stroke-width="1.3"/><path d="M300 270L497.6 326.7L497.6 197L496.7 188L493.9 179.1L489.6 170.8L483.9 163.8L477.2 158.5L470.1 155.3L327.6 114.4L320.4 113.5L313.8 115L308.1 118.7L303.7 124.5L300.9 131.8L300 140.3z" fill="#e7ebef" stroke="#6b7278" stroke-width="1.3"/><path d="M497.6 326.7L617.2 278L617.2 148.3L497.6 197z" fill="#c9d0d6"/><path d="M497.6 197L617.2 148.3" fill="none" stroke="#aab2ba" stroke-width="1"/><path d="M470.1 155.3L589.6 106.6" fill="none" stroke="#aab2ba" stroke-width="1"/><path d="M379.9 102.6L494.8 135.6L506.4 130.9L391.5 97.9z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M414.6 88.5L529.6 121.5L541.1 116.8L426.2 83.8z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M451.7 229L450.6 221.6L447.3 213.9L442 206.3L434.9 199L426.4 192.4L416.7 186.8L406.4 182.3L395.8 179.3L385.5 177.8L375.8 177.9L367.3 179.6L360.2 182.8L354.9 187.4L351.7 193.2L350.6 199.9L351.7 207.3L354.9 215L360.2 222.6L367.3 229.9L375.8 236.5L385.5 242.1L395.8 246.6L406.4 249.6L416.7 251.1L426.4 251L434.9 249.3L442 246.1L447.3 241.5L450.6 235.7z" fill="#8b959f" stroke="#6b7278" stroke-width="1.3"/><path d="M320.7 236.5L327.6 238.4L327.6 148.2L320.7 146.3z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M299.5 179.1L300 175.7L301.3 173L303.3 171.1L311 167.9L313.6 167L316.4 167.3L319.3 168.7L321.8 171L323.9 174.1L325.2 177.6L325.6 181.2L325.2 184.6L323.9 187.3L321.8 189.3L314.1 192.4L311.5 193.3L308.7 193L305.9 191.6L303.3 189.3L301.3 186.2L300 182.7z" fill="#474f57" stroke="#6b7278" stroke-width="1.3"/><path d="M317.9 184.4L317.4 180.8L316.1 177.2L314.1 174.2L311.5 171.8L308.7 170.5L305.9 170.2L303.3 171.1L301.3 173L300 175.7L299.5 179.1L300 182.7L301.3 186.2L303.3 189.3L305.9 191.6L308.7 193L311.5 193.3L314.1 192.4L316.1 190.5L317.4 187.7z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M528.5 280.3L528.1 277.6L527.1 275.4L525.6 274.2L523.7 273.9L521.7 274.8L519.8 276.5L518.3 279L517.3 282L516.9 285L517.3 287.8L518.3 289.9L519.8 291.2L521.7 291.4L523.7 290.6L525.6 288.8L527.1 286.3L528.1 283.4z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M547.7 146.1L550 111.3L557.9 91.4L569.6 75.6L577.4 67L584.2 69L595.7 78.7L601.2 96.2L600.8 135.9L586.6 209L571.2 214.9L564.3 213L555 182.7z" fill="#cccccc" stroke="#6b7278" stroke-width="1.3"/><path d="M571.2 215L561.9 184.7L554.6 148L556.9 113.3L564.8 93.4L570.4 108.1L576.5 77.6L584.3 69L589.8 92.2L595.7 78.7L601.2 96.2L600.8 135.9L592.7 175.7L586.6 209z" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M519.2 286.6L519.4 283.9L520 281.1L525.8 264.1L526.9 261.6L528.4 259.6L530.2 258.2L532 257.6L533.7 257.8L540.6 259.8L542 260.9L543 262.7L543.4 265.1L543.3 267.8L542.7 270.5L536.9 287.5L535.8 290L534.2 292.1L532.5 293.5L530.7 294.1L529 293.8L522.1 291.8L520.7 290.7L519.7 288.9z" fill="#6f777f" stroke="#6b7278" stroke-width="1.3"/><path d="M542.7 270.5L543.3 267.8L543.4 265.1L543 262.7L542 260.9L540.6 259.8L538.9 259.5L537.1 260.1L535.3 261.5L533.8 263.6L532.7 266.1L526.9 283.1L526.2 285.9L526.1 288.5L526.6 290.9L527.6 292.7L529 293.8L530.7 294.1L532.5 293.5L534.3 292.1L535.8 290L536.9 287.5z" fill="#8b959f" stroke="#6b7278" stroke-width="1.3"/><path d="M534.2 284.4L534 283L533.3 282.1L532.4 281.8L531.4 282.2L530.5 283.3L529.8 284.7L529.6 286.3L529.8 287.6L530.5 288.5L531.4 288.8L532.4 288.4L533.3 287.4L534 285.9z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M540 267.4L539.8 266L539.1 265.1L538.2 264.8L537.2 265.2L536.2 266.2L535.6 267.7L535.4 269.2L535.6 270.6L536.2 271.5L537.2 271.8L538.2 271.4L539.1 270.4L539.8 268.9z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M534.2 271.7L534.4 269L535.1 266.3L536.4 263.9L537.9 261.9L592 209.7L593.8 208.5L595.5 208L597.2 208.4L604.1 210.4L605.4 211.6L606.3 213.6L606.7 216L606.5 218.7L605.8 221.4L604.6 223.9L603 225.8L548.9 278L547.2 279.3L545.4 279.7L543.7 279.3L536.8 277.3L535.5 276.1L534.6 274.2z" fill="#7c9cbe" stroke="#6b7278" stroke-width="1.3"/><path d="M603 225.8L604.6 223.9L605.8 221.4L606.5 218.7L606.7 216L606.3 213.6L605.4 211.6L604.1 210.4L602.4 210L600.6 210.4L598.9 211.7L544.8 263.9L543.2 265.8L542 268.3L541.3 271L541.1 273.7L541.5 276.2L542.4 278.1L543.7 279.3L545.4 279.7L547.2 279.3L548.9 278z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M549.2 270L549 268.6L548.3 267.7L547.4 267.4L546.4 267.9L545.4 268.9L544.8 270.3L544.6 271.9L544.8 273.3L545.4 274.2L546.4 274.5L547.4 274L548.3 273L549 271.6z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M603.2 217.8L603 216.5L602.4 215.5L601.4 215.3L600.4 215.7L599.5 216.7L598.8 218.2L598.6 219.7L598.8 221.1L599.5 222L600.4 222.3L601.4 221.9L602.4 220.8L603 219.4z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M566.3 211.2L566.8 208.4L567.8 205.8L569.3 203.7L571 202.1L572.8 201.3L574.5 201.4L581.4 203.3L612.6 212.8L614.1 213.7L615.2 215.3L615.8 217.6L615.9 220.2L615.3 223L614.3 225.6L612.9 227.8L611.1 229.3L609.3 230.1L607.6 230.1L600.7 228.1L569.5 218.6L568 217.7L566.9 216.1L566.3 213.8z" fill="#b8bcbf" stroke="#6b7278" stroke-width="1.3"/><path d="M607.6 230.1L609.3 230.1L611.1 229.3L612.9 227.8L614.3 225.6L615.3 223L615.9 220.2L615.8 217.6L615.2 215.4L614.1 213.7L612.7 212.8L581.4 203.3L579.7 203.3L577.9 204.1L576.2 205.6L574.7 207.8L573.7 210.4L573.2 213.2L573.2 215.8L573.8 218L574.9 219.7L576.4 220.6z" fill="#e7ebef" stroke="#6b7278" stroke-width="1.3"/><path d="M581.2 211L581 209.7L580.3 208.8L579.4 208.5L578.4 208.9L577.5 209.9L576.8 211.4L576.6 212.9L576.8 214.3L577.5 215.2L578.4 215.5L579.4 215.1L580.3 214L581 212.6z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M612.4 220.5L612.2 219.1L611.6 218.2L610.6 217.9L609.6 218.3L608.7 219.4L608 220.8L607.8 222.4L608 223.7L608.7 224.6L609.6 224.9L610.6 224.5L611.6 223.5L612.2 222z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/></svg>
\ No newline at end of file
```
