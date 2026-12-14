---
id: DLG-MOTION-04.CR-1
target: DLG-MOTION-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 449dafe23b4c
to: 993b8422c3d2
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/layers.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 250 104" width="250" height="104" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="250" height="104" fill="#f7f8fa"/><rect x="24" y="74" width="78" height="18" rx="2" fill="#c9ced3" stroke="#6b7278" stroke-width="1.3"/><text x="63" y="87.5" fill="#222" font-size="12" text-anchor="middle">Crank</text><rect x="82" y="48" width="108" height="18" rx="2" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><text x="136" y="61.5" fill="#222" font-size="12" text-anchor="middle">Coupler</text><rect x="164" y="22" width="70" height="18" rx="2" fill="#e7ebef" stroke="#6b7278" stroke-width="1.3"/><text x="199" y="35.5" fill="#222" font-size="12" text-anchor="middle">Rocker</text><rect x="31" y="70" width="6" height="28" rx="0" fill="#59636d" stroke="#6b7278" stroke-width="1"/><rect x="89" y="44" width="6" height="52" rx="0" fill="#59636d" stroke="#6b7278" stroke-width="1"/><rect x="171" y="18" width="6" height="52" rx="0" fill="#59636d" stroke="#6b7278" stroke-width="1"/><rect x="223" y="18" width="6" height="80" rx="0" fill="#59636d" stroke="#6b7278" stroke-width="1"/><text x="246" y="87" fill="#4a5157" font-size="12" text-anchor="end" font-weight="600">1</text><text x="246" y="61" fill="#4a5157" font-size="12" text-anchor="end" font-weight="600">2</text><text x="246" y="35" fill="#4a5157" font-size="12" text-anchor="end" font-weight="600">3</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,47 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/motion"
+@Screen(title: "flying toaster — HackCAD", id: "DLG-MOTION-04", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Model", type: "3D print", units: "mm · 0.01", selected: "Sketch: linkage", hint: "Check the sizes, then press Enter to make the three links") tools: {
+  MotionTools(on: "Make links")
+} left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Body left") { ProcessChip(process: "print") }
+    TreeWidgetItem("Body right") { ProcessChip(process: "print") }
+    TreeWidgetItem("N20 motor") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Sketch: linkage").selected()
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Motion").selected(); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
+} viewport: {
+  Viewport(picture: "DLG-MOTION-04/viewport.svg", cube: "shared/cube-iso.svg")
+} right: {
+  VBoxLayout(alignment: .leading, spacing: 12) {
+    HStack(spacing: 8) { Text("Make links").bold(); Callout(1) }
+    FormLayout {
+      FormRow("Thickness:") { LineEdit("3 mm").state(.focused) }
+      FormRow("Width:") { LineEdit("6 mm") }
+      FormRow("Pin diameter:") { LineEdit("2 mm") }
+    }
+    .id("E1")
+    HStack(spacing: 6) { Label("Pin fit"); ComboBox(items: ["Running fit", "Press fit"], currentText: "Running fit").frame(width: 150).id("E2"); Callout(2) }
+    Separator()
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 6) { CheckBox("Stack in layers", checked: true); Callout(3) }
+      Image("DLG-MOTION-04/layers.svg").resizable().frame(width: 250, height: 104)
+      Text("Layer 1 Crank, layer 2 Coupler, layer 3 Rocker").font(.caption).foregroundStyle(.secondary)
+    }
+    .id("E3")
+    Separator()
+    HStack(spacing: 8) { Text("Names").bold(); Callout(4) }
+    VStack(spacing: 6) { LineEdit("Crank").frame(width: 256); LineEdit("Coupler").frame(width: 256); LineEdit("Rocker").frame(width: 256) }.frame(width: 256).id("E4")
+    Spacer()
+    PanelEnd()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Split"); Step(label: "N20 motor"); Step(label: "Sketch: linkage"); Step(label: "Make links · preview", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M90 206.9L91.7 187.8L96.6 171.3L104.5 158.6L114.8 150.4L126.7 147.5L454 68.5L466.8 71L722.6 172.1L735.4 179.8L747.3 192.2L757.6 208.4L765.5 227.3L770.4 247.7L772.1 268.2L772.1 561.3L444.7 640.3L90 500z" fill="#dfe4e8" stroke="#6b7278" stroke-width="1.3"/><path d="M90 500L444.7 640.3L444.7 347.2L443.1 326.7L438.1 306.3L430.2 287.4L420 271.2L408.1 258.8L395.2 251.2L139.5 150L126.7 147.5L114.7 150.5L104.5 158.5L96.6 171.3L91.7 187.8L90 206.9z" fill="#e7ebef" stroke="#6b7278" stroke-width="1.3"/><path d="M444.7 640.3L772.1 561.3L772.1 268.2L444.7 347.2z" fill="#c9d0d6"/><path d="M444.7 347.2L772.1 268.2" fill="none" stroke="#aab2ba" stroke-width="1"/><path d="M395.2 251.2L722.6 172.1" fill="none" stroke="#aab2ba" stroke-width="1"/><path d="M269.8 134.3L476.1 215.9L507.8 208.2L301.5 126.6z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M364.9 111.3L571.1 192.9L602.8 185.3L396.6 103.7z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M362.2 416.5L360.3 399.8L354.4 382.3L344.9 364.7L332.2 347.8L316.9 332.4L299.5 319L281 308.3L262 300.8L243.5 296.8L226.1 296.5L210.8 299.8L198.1 306.6L188.6 316.7L182.7 329.6L180.7 344.7L182.7 361.4L188.6 378.9L198.1 396.5L210.8 413.4L226.1 428.9L243.5 442.3L262 452.9L281 460.4L299.5 464.4L316.9 464.8L332.2 461.5L344.9 454.6L354.4 444.5L360.3 431.6z" fill="#8b959f" stroke="#6b7278" stroke-width="1.3"/><path d="M127.1 425.5L139.5 430.4L139.5 226.5L127.1 221.6z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M74.6 291.4L75.4 283.9L77.7 277.7L81.4 273.5L86 271.7L107.1 266.6L112.2 267.4L117.3 270.6L121.9 276.1L125.5 283.1L127.9 291.2L128.7 299.4L127.9 306.9L125.5 313.1L121.9 317.3L117.3 319.1L96.2 324.2L91.1 323.4L86 320.2L81.4 314.7L77.7 307.6L75.4 299.6z" fill="#474f57" stroke="#6b7278" stroke-width="1.3"/><path d="M107.6 304.5L106.8 296.3L104.4 288.2L100.8 281.1L96.2 275.7L91.1 272.4L86 271.7L81.4 273.5L77.7 277.7L75.4 283.9L74.6 291.4L75.4 299.6L77.7 307.6L81.4 314.7L86 320.2L91.1 323.4L96.2 324.2L100.8 322.4L104.4 318.2L106.8 312z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M529.2 543.4L528.3 537.1L525.5 532.1L521.3 528.8L516.1 527.8L510.6 529.1L505.5 532.6L501.2 537.9L498.5 544.3L497.5 551.1L498.5 557.4L501.2 562.5L505.5 565.7L510.6 566.8L516.1 565.4L521.3 561.9L525.5 556.6L528.3 550.2z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M501.8 554.7L502 548.7L503.8 542.7L519.6 505.7L522.8 500.3L526.9 496.1L531.7 493.4L536.6 492.5L541.3 493.5L553.6 498.4L557.5 501.2L560.2 505.6L561.5 511.1L561.2 517.1L559.4 523.1L543.6 560L540.5 565.5L536.3 569.7L531.5 572.4L526.6 573.3L522 572.3L509.6 567.4L505.7 564.5L503 560.2z" fill="#7094bc" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3" fill-opacity="0.8"/><path d="M559.4 523.1L561.2 517.1L561.5 511.1L560.2 505.6L557.5 501.2L553.6 498.4L549 497.4L544.1 498.3L539.3 501L535.1 505.2L532 510.6L516.2 547.6L514.4 553.6L514.1 559.6L515.4 565.1L518.1 569.4L522 572.3L526.6 573.3L531.5 572.4L536.3 569.7L540.5 565.4L543.6 560z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3" fill-opacity="0.8"/><path d="M536.2 552.3L535.6 549.1L533.8 546.9L531.3 546L528.5 546.7L525.9 548.8L524.2 551.9L523.5 555.3L524.2 558.5L525.9 560.7L528.5 561.6L531.3 560.9L533.8 558.8L535.6 555.7z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M552.1 515.3L551.4 512.2L549.7 509.9L547.1 509.1L544.3 509.8L541.8 511.8L540 514.9L539.4 518.4L540 521.6L541.8 523.8L544.3 524.7L547.1 524L549.7 521.9L551.4 518.8z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M534 523.3L534.5 517.2L536.6 511.2L539.9 506L544.2 502L692.2 398.1L697 395.8L702 395.2L706.5 396.6L718.9 401.4L722.5 404.6L725 409.2L726 414.8L725.5 420.8L723.5 426.8L720.1 432L715.9 436.1L567.9 539.9L563 542.3L558.1 542.8L553.6 541.5L541.2 536.6L537.5 533.5L535 528.9z" fill="#7094bc" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3" fill-opacity="0.8"/><path d="M715.9 436L720.2 432L723.5 426.8L725.5 420.8L726 414.8L725 409.2L722.5 404.6L718.9 401.4L714.3 400.1L709.4 400.6L704.6 403L556.6 506.9L552.3 510.9L549 516.1L546.9 522.1L546.4 528.2L547.4 533.8L549.9 538.4L553.6 541.5L558.1 542.8L563 542.3L567.9 539.9z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3" fill-opacity="0.8"/><path d="M568.6 521.9L567.9 518.7L566.2 516.5L563.6 515.6L560.8 516.3L558.3 518.4L556.5 521.5L555.9 524.9L556.5 528.1L558.3 530.3L560.8 531.2L563.6 530.5L566.2 528.4L567.9 525.3z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M716.5 418L715.9 414.9L714.2 412.6L711.6 411.8L708.8 412.4L706.3 414.5L704.5 417.6L703.9 421.1L704.5 424.2L706.3 426.5L708.8 427.3L711.6 426.7L714.2 424.6L715.9 421.5z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M613.1 392.9L614.6 386.8L617.4 381.2L621.4 376.7L626.1 373.6L631 372.3L635.8 372.9L721.2 402.3L733.6 407.2L737.7 409.6L740.7 413.7L742.3 418.9L742.4 424.9L741 431L738.1 436.6L734.2 441.1L729.5 444.2L724.5 445.5L719.8 444.9L634.3 415.5L621.9 410.6L617.9 408.2L614.9 404.1L613.2 398.9z" fill="#7094bc" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3" fill-opacity="0.8"/><path d="M719.8 444.9L724.5 445.5L729.5 444.2L734.2 441.1L738.1 436.6L741 431L742.4 424.9L742.3 419L740.7 413.7L737.7 409.6L733.6 407.2L648.1 377.8L643.4 377.2L638.4 378.5L633.8 381.6L629.8 386.1L627 391.7L625.5 397.8L625.6 403.8L627.2 409L630.2 413.1L634.3 415.5z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3" fill-opacity="0.8"/><path d="M647.6 395.1L646.9 391.9L645.2 389.7L642.6 388.8L639.8 389.5L637.3 391.6L635.5 394.7L634.9 398.2L635.5 401.3L637.3 403.6L639.8 404.4L642.6 403.7L645.2 401.7L646.9 398.6z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M733 424.5L732.4 421.4L730.7 419.1L728.1 418.3L725.3 419L722.8 421L721 424.1L720.4 427.6L721 430.8L722.8 433L725.3 433.9L728.1 433.2L730.7 431.1L732.4 428z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M546 538.6L656 604.6" fill="none" stroke="#444" stroke-width="1"/><rect x="633.3" y="598.6" width="45.5" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="656" y="614.6" fill="#222" font-size="13" text-anchor="middle">Crank</text><path d="M660.9 465L730.9 529" fill="none" stroke="#444" stroke-width="1"/><rect x="701.8" y="523" width="58.1" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="730.9" y="539" fill="#222" font-size="13" text-anchor="middle">Coupler</text><path d="M641.2 396.6L601.2 336.6" fill="none" stroke="#444" stroke-width="1"/><rect x="575.3" y="320.6" width="51.8" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="601.2" y="336.6" fill="#222" font-size="13" text-anchor="middle">Rocker</text></svg>
\ No newline at end of file
```
