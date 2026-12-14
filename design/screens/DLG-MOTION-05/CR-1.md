---
id: DLG-MOTION-05.CR-1
target: DLG-MOTION-05
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 353cfb6b14d4
to: 92e7cf97d91b
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,48 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/motion"
+@Screen(title: "flying toaster — HackCAD", id: "DLG-MOTION-05", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Model", type: "3D print", units: "mm · 0.01", selected: "Wing mechanism", hint: "Pick a plane or a face to mirror about, then press Enter") tools: {
+  MotionTools(on: "Mirror mechanism")
+} left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Body left") { ProcessChip(process: "print") }
+    TreeWidgetItem("Body right") { ProcessChip(process: "print") }
+    TreeWidgetItem("N20 motor") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Wing mechanism", expanded: true) {
+      TreeWidgetItem("Crank") { ProcessChip(process: "print") }
+      TreeWidgetItem("Coupler") { ProcessChip(process: "print") }
+      TreeWidgetItem("Rocker") { ProcessChip(process: "print") }
+    }
+    .selected()
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Motion").selected(); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
+} viewport: {
+  Viewport(picture: "DLG-MOTION-05/viewport.svg", cube: "shared/cube-iso.svg")
+} right: {
+  VBoxLayout(alignment: .leading, spacing: 14) {
+    Text("Mirror mechanism").bold()
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 8) { Label("What is copied"); Callout(1) }
+      VStack(alignment: .leading, spacing: 4) { Text("Wing mechanism"); Text("3 bodies, 4 joints, 1 motor").bold() }
+        .padding(8).frame(width: 256, alignment: .leading).background(.surface).border(.separator).cornerRadius(3).id("E1")
+    }
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 8) { Label("Mirror about"); Callout(2) }
+      ComboBox(items: ["Right plane", "Front plane", "Top plane", "Pick a face"], currentText: "Right plane").frame(width: 256).id("E2")
+    }
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 8) { CheckBox("Shared input", checked: true).id("E3"); Callout(3) }
+      Text("Both sides turn with the same motor").foregroundStyle(.secondary)
+    }
+    Spacer()
+    PanelEnd()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Make links"); Step(label: "Joints"); Step(label: "Drive: N20 motor"); Step(label: "Wing"); Step(label: "Mirror mechanism · preview", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M184.2 176.5L188 120.4L200.9 87.7L219.9 61.4L232.6 46.9L243.9 50.5L262.6 65.3L271.7 93.2L271 157.1L247.8 276L222.6 286.7L211.3 283.2L196.1 235.1z" fill="#7094bc" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3" fill-opacity="0.6"/><path d="M222.6 286.7L207.4 238.6L195.5 180.1L199.2 124L212.1 91.2L221.3 114.6L231.2 65L243.9 50.5L252.9 87.6L262.6 65.3L271.7 93.2L271 157.1L257.7 221.8L247.8 276z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3" fill-opacity="0.6"/><path d="M170 281L171.5 267.4L176 255.7L183.2 246.6L192.5 240.9L387.8 153.7L398.7 151.7L410.3 153.5L643 226.6L654.7 232.2L665.6 241L674.9 252.6L682.1 266.1L686.6 280.7L688.1 295.3L688.1 504.3L492.8 591.5L170 490z" fill="#dfe4e8" stroke="#6b7278" stroke-width="1.3"/><path d="M170 490L492.8 591.5L492.8 382.5L491.3 367.9L486.8 353.3L479.6 339.8L470.3 328.2L459.4 319.3L447.8 313.8L215 240.7L203.4 238.8L192.5 240.9L183.2 246.6L176 255.7L171.5 267.4L170 281z" fill="#e7ebef" stroke="#6b7278" stroke-width="1.3"/><path d="M492.8 591.5L688.1 504.3L688.1 295.3L492.8 382.5z" fill="#c9d0d6"/><path d="M492.8 382.5L688.1 295.3" fill="none" stroke="#aab2ba" stroke-width="1"/><path d="M447.8 313.8L643 226.6" fill="none" stroke="#aab2ba" stroke-width="1"/><path d="M300.6 219.6L488.2 278.6L507.1 270.2L319.5 211.2z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M357.3 194.3L544.9 253.3L563.8 244.9L376.2 185.9z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M417.7 431.6L415.9 419.7L410.6 407.2L402 394.6L390.4 382.5L376.4 371.4L360.7 361.8L343.8 354.1L326.5 348.7L309.6 345.7L293.9 345.4L279.9 347.7L268.4 352.6L259.7 359.7L254.4 368.9L252.6 379.7L254.4 391.6L259.7 404.1L268.4 416.7L279.9 428.8L293.9 439.9L309.6 449.4L326.5 457.1L343.8 462.6L360.7 465.5L376.4 465.8L390.4 463.5L402 458.7L410.6 451.5L415.9 442.3z" fill="#8b959f" stroke="#6b7278" stroke-width="1.3"/><path d="M203.8 437L215 440.6L215 295.2L203.8 291.6z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M169.2 345.4L169.9 340L172.1 335.6L175.4 332.6L188 327L192.2 325.7L196.8 326.3L201.4 328.6L205.6 332.5L209 337.6L211.1 343.3L211.8 349.2L211.1 354.6L209 359L205.6 361.9L193 367.6L188.9 368.8L184.2 368.3L179.6 365.9L175.4 362L172.1 356.9L169.9 351.2z" fill="#474f57" stroke="#6b7278" stroke-width="1.3"/><path d="M199.2 354.8L198.5 349L196.4 343.2L193 338.2L188.9 334.3L184.2 331.9L179.6 331.3L175.4 332.6L172.1 335.6L169.9 340L169.2 345.4L169.9 351.2L172.1 356.9L175.4 362L179.6 365.9L184.2 368.3L188.9 368.8L193 367.6L196.4 364.6L198.5 360.2z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M543.2 514.5L542.6 510L541 506.7L538.5 504.8L535.4 504.5L532.1 506L529 509L526.5 513.1L524.9 518L524.3 522.9L524.9 527.3L526.5 530.7L529 532.6L532.1 532.8L535.4 531.4L538.5 528.4L541 524.2L542.6 519.4z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M574.6 299.2L578.3 243.1L591.2 210.4L610.3 184.1L623 169.7L634.3 173.2L652.9 188L662 215.9L661.4 279.9L638.1 398.8L612.9 409.4L601.7 405.9L586.5 357.8z" fill="#cccccc" stroke="#1f6fd0" stroke-width="2"/><path d="M612.9 409.4L597.8 361.3L585.9 302.8L589.6 246.7L602.5 213.9L611.6 237.3L621.6 187.7L634.3 173.2L643.3 210.3L652.9 188L662 215.9L661.4 279.8L648.1 344.5L638.1 398.7z" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><path d="M528.1 525.5L528.3 521.1L529.3 516.7L538.8 488.9L540.6 484.7L543.1 481.3L546 478.9L548.9 477.8L551.7 478.1L562.9 481.6L565.2 483.3L566.9 486.2L567.6 489.9L567.5 494.3L566.4 498.7L557 526.5L555.1 530.7L552.6 534.1L549.8 536.5L546.8 537.6L544 537.3L532.8 533.8L530.5 532.1L528.9 529.2z" fill="#6f777f" stroke="#6b7278" stroke-width="1.3"/><path d="M566.4 498.7L567.5 494.3L567.6 489.9L566.9 486.2L565.2 483.3L562.9 481.7L560.2 481.4L557.2 482.5L554.4 484.8L551.9 488.3L550 492.4L540.6 520.2L539.5 524.7L539.4 529L540.1 532.8L541.7 535.6L544 537.3L546.8 537.6L549.8 536.5L552.6 534.1L555.1 530.7L557 526.6z" fill="#8b959f" stroke="#6b7278" stroke-width="1.3"/><path d="M552.6 521.7L552.2 519.5L551.1 518.1L549.6 517.7L547.9 518.5L546.4 520.2L545.4 522.5L545 525.1L545.4 527.3L546.4 528.7L547.9 529.1L549.6 528.3L551.1 526.6L552.2 524.2z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M562 493.9L561.6 491.7L560.6 490.3L559.1 489.9L557.4 490.6L555.9 492.4L554.8 494.7L554.4 497.3L554.8 499.5L555.9 500.9L557.4 501.3L559.1 500.5L560.6 498.8L561.6 496.4z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M552.5 501.6L552.9 497.3L554.1 492.8L556 488.8L558.6 485.5L646.9 397.5L649.8 395.4L652.7 394.5L655.4 395.1L666.7 398.6L668.9 400.5L670.4 403.5L671 407.4L670.6 411.8L669.4 416.2L667.5 420.3L664.9 423.5L576.6 511.5L573.7 513.7L570.8 514.5L568.1 514L556.8 510.5L554.6 508.6L553.1 505.5z" fill="#7c9cbe" stroke="#6b7278" stroke-width="1.3"/><path d="M664.9 423.5L667.5 420.3L669.4 416.2L670.6 411.8L671 407.4L670.4 403.5L668.9 400.5L666.7 398.6L664 398L661 398.9L658.2 401.1L569.9 489.1L567.3 492.3L565.3 496.4L564.1 500.8L563.8 505.2L564.4 509.1L565.9 512.1L568.1 514L570.8 514.5L573.7 513.7L576.6 511.5z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M577 498.6L576.6 496.4L575.6 495L574.1 494.6L572.4 495.3L570.9 497.1L569.8 499.4L569.5 502L569.8 504.2L570.9 505.6L572.4 506L574.1 505.2L575.6 503.5L576.6 501.1z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M665.3 410.6L664.9 408.4L663.9 407L662.4 406.6L660.7 407.4L659.2 409.1L658.1 411.5L657.7 414L658.1 416.2L659.2 417.6L660.7 418L662.4 417.2L663.9 415.5L664.9 413.2z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M604.9 402.9L605.8 398.4L607.5 394.1L609.8 390.5L612.6 387.9L615.6 386.5L618.4 386.4L669.4 399.4L680.7 402.9L683.1 404.3L684.9 406.9L685.8 410.5L685.9 414.7L685 419.2L683.4 423.4L681 427.1L678.2 429.7L675.2 431.1L672.4 431.1L621.4 418.2L610.1 414.6L607.7 413.3L605.9 410.7L605 407.1z" fill="#b8bcbf" stroke="#6b7278" stroke-width="1.3"/><path d="M672.4 431.1L675.2 431.1L678.2 429.7L681 427.1L683.3 423.4L685 419.2L685.9 414.7L685.8 410.5L684.9 406.9L683.1 404.3L680.7 402.9L629.7 390L626.8 390L623.9 391.4L621.1 394.1L618.7 397.7L617 401.9L616.2 406.4L616.2 410.6L617.2 414.2L619 416.8L621.4 418.2z" fill="#e7ebef" stroke="#6b7278" stroke-width="1.3"/><path d="M629.3 402.4L628.9 400.2L627.9 398.8L626.4 398.4L624.7 399.1L623.2 400.9L622.1 403.2L621.8 405.8L622.1 408L623.2 409.4L624.7 409.8L626.4 409L627.9 407.3L628.9 404.9z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M680.3 415.3L679.9 413.1L678.9 411.7L677.4 411.3L675.7 412.1L674.2 413.8L673.1 416.2L672.8 418.7L673.1 420.9L674.2 422.3L675.7 422.7L677.4 422L678.9 420.2L679.9 417.9z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M287.3 569.5L570.8 443L570.8 70.4L287.3 197z" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.2" stroke-dasharray="10 4 2 4" fill-opacity="0.07"/><rect x="525.1" y="42.4" width="83.4" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="566.8" y="58.4" fill="#222" font-size="13" text-anchor="middle">Right plane</text></svg>
\ No newline at end of file
```
