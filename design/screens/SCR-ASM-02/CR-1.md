---
id: SCR-ASM-02.CR-1
target: SCR-ASM-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 9f2da7c778d1
to: 0c0d2d2546e5
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,63 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/motion"
+@Screen(title: "retro handheld — HackCAD", id: "SCR-ASM-02", device: .wide)
+
+AppWindow(tab: "Assembly", type: "Electronics", units: "mm · 0.01", selected: "1 overlap", hint: "Space switches between assembled and exploded") tools: {
+  AssemblyTools(on: "Explode")
+} left: {
+  Label("Assembly tree")
+  TreeWidget {
+    TreeWidgetItem("Back shell") { ProcessChip(process: "print") }
+    TreeWidgetItem("LiPo") { ProcessChip(process: "bought", on: true) }.selected()
+    TreeWidgetItem("Controller board") { ProcessChip(process: "CNC", on: true) }.selected()
+    TreeWidgetItem("Display 5 in") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Front shell") { ProcessChip(process: "print") }
+    TreeWidgetItem("D-pad cap") { ProcessChip(process: "print") }
+    TreeWidgetItem("Button cap × 4") { ProcessChip(process: "print") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Joints")
+  VStack(alignment: .leading, spacing: 2) {
+    JointRow(mark: "fixed", name: "Front shell to Back shell", detail: "Fixed")
+    JointRow(mark: "slider", name: "Button cap on Front shell", detail: "Slider · 0 to 0.6 mm")
+    JointRow(mark: "fixed", name: "Display to Front shell", detail: "Fixed", auto: true)
+  }
+  .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
+} viewport: {
+  Viewport(picture: "SCR-ASM-02/viewport.svg", cube: "shared/cube-iso.svg")
+} right: {
+  VBoxLayout(alignment: .leading, spacing: 9) {
+    HStack(spacing: 8) { Text("Explode").bold(); Callout(1) }
+    VStack(spacing: 2) {
+      Slider(value: 75, maximum: 100)
+      HStack { Text("Assembled").font(.caption); Spacer(); Text("Exploded").font(.caption) }
+    }
+    .frame(width: 250).id("E1")
+    HStack(spacing: 8) { Text("Build order"); Callout(2) }
+    ListWidget {
+      ListWidgetItem("1  Back shell"); ListWidgetItem("2  LiPo"); ListWidgetItem("3  Controller board"); ListWidgetItem("4  Display 5 in").selected(); ListWidgetItem("5  Front shell"); ListWidgetItem("6  D-pad cap"); ListWidgetItem("7  Button cap × 4")
+    }
+    .id("E2")
+    Separator()
+    Text("Interference").bold()
+    HStack(spacing: 6) { Label("Positions"); ComboBox(items: ["As shown", "All open", "All closed"], currentText: "As shown").frame(width: 130).id("E7"); Callout(7) }
+    HStack(spacing: 6) { CheckBox("Include reference parts", checked: true).id("E3"); Callout(3) }
+    VStack(alignment: .leading, spacing: 4) {
+      HStack(spacing: 8) { Text("⚠ Overlaps").bold().foregroundStyle(.red); Callout(4) }
+      HStack { Text("LiPo and Controller board"); Spacer(); Text("3.2 mm³").bold() }.padding(6).frame(width: 256).border(.red, width: 2).cornerRadius(3).id("E4")
+    }
+    VStack(alignment: .leading, spacing: 4) {
+      HStack(spacing: 8) { Text("Intended fits").bold(); Callout(5) }
+      HStack { Text("Display 5 in and Front shell"); Spacer(); Text("Press fit") }.padding(6).frame(width: 256).border(.separator).cornerRadius(3).id("E5")
+    }
+    VStack(alignment: .leading, spacing: 4) {
+      HStack(spacing: 8) { Text("Tightest gap").bold(); Callout(6) }
+      Text("0.2 mm · Front shell to Back shell").id("E6")
+    }
+    Spacer()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Shells"); Step(label: "Controller board"); Step(label: "Display"); Step(label: "Caps"); Step(label: "Joints"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><defs><pattern id="h" width="7" height="7" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><path d="M0 0v7" stroke="#c92a2a" stroke-width="3"/></pattern></defs><rect width="904" height="682" fill="#f7f8fa"/><path d="M164.3 451.1L166.7 441.9L197 379.7L203.3 371.2L213.1 364L225.8 358.4L240.5 355L256.2 354L271.8 355.4L657.8 420.4L672.3 424.1L684.6 429.9L694 437.4L699.8 446L701.6 455.2L701.6 484.1L699.3 493.3L668.9 555.5L662.6 564L652.8 571.2L640.1 576.8L625.4 580.2L609.7 581.2L594.1 579.9L208.2 514.8L193.7 511.1L181.3 505.3L171.9 497.9L166.1 489.2L164.3 480z" fill="#7c9cbe" stroke="#6b7278" stroke-width="1.3"/><path d="M594.1 550.9L609.7 552.3L625.4 551.3L640.1 547.8L652.8 542.3L662.6 535.1L668.9 526.5L699.3 464.4L701.6 455.2L699.8 446L694 437.4L684.6 429.9L672.3 424.1L657.8 420.4L271.8 355.4L256.2 354L240.5 355L225.8 358.4L213.1 364L203.3 371.2L197 379.7L166.7 441.9L164.3 451.1L166.1 460.3L171.9 468.9L181.3 476.4L193.7 482.2L208.2 485.9z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M597.1 544.7L609.9 545.8L622.8 545L634.8 542.2L645.2 537.7L653.2 531.7L658.4 524.8L688.7 462.6L690.6 455.1L689.1 447.6L684.4 440.5L676.7 434.4L666.6 429.7L654.7 426.6L268.8 361.6L256 360.5L243.2 361.3L231.2 364.1L220.8 368.6L212.7 374.6L207.6 381.5L177.2 443.7L175.3 451.2L176.8 458.7L181.5 465.8L189.2 471.9L199.3 476.6L211.2 479.7z" fill="#7fa6d2" stroke="#6b7278" stroke-width="1.3"/><path d="M184 465L184 155.7" fill="none" stroke="#8b939b" stroke-width="1.2" stroke-dasharray="5 4"/><path d="M633.4 540.7L633.4 231.5" fill="none" stroke="#8b939b" stroke-width="1.2" stroke-dasharray="5 4"/><path d="M326.8 418.8L501.3 448.2L501.3 430.4L326.8 401z" fill="#d5b971" stroke="#6b7278" stroke-width="1.3"/><path d="M501.3 448.2L530.1 389.2L530.1 371.4L501.3 430.4z" fill="#bca364" stroke="#6b7278" stroke-width="1.3"/><path d="M326.8 401L501.3 430.4L530.1 371.4L355.6 342z" fill="#e6c77a" stroke="#6b7278" stroke-width="1.3"/><path d="M433.3 405.5L486.2 414.4L499.8 386.4L447 377.5z" fill="url(#h)" stroke="#c92a2a" stroke-width="2"/><path d="M186.3 327.8L187.8 322L218.1 259.8L222.2 254.4L228.4 249.8L236.5 246.3L245.8 244.1L255.8 243.4L265.8 244.3L651.7 309.4L660.9 311.7L668.8 315.4L674.8 320.1L678.5 325.6L679.6 331.5L679.6 337.1L678.1 342.9L647.8 405.1L643.8 410.5L637.5 415.1L629.4 418.6L620.1 420.8L610.1 421.5L600.2 420.6L214.2 355.5L205 353.2L197.1 349.5L191.2 344.8L187.5 339.3L186.3 333.4z" fill="#98b5a2" stroke="#6b7278" stroke-width="1.3"/><path d="M600.2 415L610.1 415.9L620.1 415.2L629.4 413.1L637.5 409.5L643.8 404.9L647.8 399.5L678.1 337.4L679.6 331.5L678.5 325.6L674.8 320.1L668.8 315.4L660.9 311.7L651.7 309.4L265.8 244.3L255.8 243.4L245.8 244.1L236.5 246.3L228.4 249.8L222.2 254.4L218.1 259.8L187.8 322L186.3 327.8L187.5 333.7L191.2 339.2L197.1 343.9L205 347.6L214.2 350z" fill="#bfe3cb" stroke="#6b7278" stroke-width="1.3"/><path d="M249.8 288.7L265.7 291.4L265.7 284.7L249.8 282z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M265.7 291.4L270.2 282.1L270.2 275.4L265.7 284.7z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M249.8 282L265.7 284.7L270.2 275.4L254.4 272.7z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M268.7 308.7L284.5 311.4L284.5 304.7L268.7 302z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M284.5 311.4L289.1 302.1L289.1 295.4L284.5 304.7z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M268.7 302L284.5 304.7L289.1 295.4L273.2 292.7z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M234.7 319.8L250.5 322.5L250.5 315.8L234.7 313.1z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M250.5 322.5L255.1 313.1L255.1 306.5L250.5 315.8z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M234.7 313.1L250.5 315.8L255.1 306.5L239.2 303.8z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M215.8 299.8L231.7 302.5L231.7 295.8L215.8 293.1z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M231.7 302.5L236.2 293.1L236.2 286.5L231.7 295.8z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M215.8 293.1L231.7 295.8L236.2 286.5L220.4 283.8z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M622.9 344.9L638.8 347.5L638.8 340.9L622.9 338.2z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M638.8 347.5L643.4 338.2L643.4 331.5L638.8 340.9z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M622.9 338.2L638.8 340.9L643.4 331.5L627.5 328.9z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M641.8 364.9L657.7 367.5L657.7 360.9L641.8 358.2z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M657.7 367.5L662.2 358.2L662.2 351.5L657.7 360.9z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M641.8 358.2L657.7 360.9L662.2 351.5L646.3 348.9z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M607.8 375.9L623.6 378.6L623.6 371.9L607.8 369.3z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M623.6 378.6L628.2 369.3L628.2 362.6L623.6 371.9z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M607.8 369.3L623.6 371.9L628.2 362.6L612.3 360z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M588.9 356L604.8 358.6L604.8 352L588.9 349.3z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M604.8 358.6L609.3 349.3L609.3 342.6L604.8 352z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M588.9 349.3L604.8 352L609.3 342.6L593.5 340z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M299.6 298.6L516.4 335.2L516.4 324L299.6 287.5z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M516.4 335.2L557.3 251.3L557.3 240.1L516.4 324z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M299.6 287.5L516.4 324L557.3 240.1L340.5 203.6z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M164.3 190.8L166.7 181.6L197 119.4L203.3 110.9L213.1 103.7L225.8 98.1L240.5 94.7L256.2 93.7L271.8 95.1L657.8 160.1L672.3 163.8L684.6 169.6L694 177.1L699.8 185.7L701.6 194.9L701.6 221.6L699.3 230.8L668.9 292.9L662.6 301.5L652.8 308.7L640.1 314.2L625.4 317.6L609.7 318.7L594.1 317.3L208.2 252.3L193.7 248.6L181.3 242.8L171.9 235.3L166.1 226.7L164.3 217.5z" fill="#b8bcbf" stroke="#6b7278" stroke-width="1.3"/><path d="M594.1 290.6L609.7 292L625.4 290.9L640.1 287.5L652.8 282L662.6 274.8L668.9 266.2L699.3 204.1L701.6 194.9L699.8 185.7L694 177.1L684.6 169.6L672.3 163.8L657.8 160.1L271.8 95.1L256.2 93.7L240.5 94.7L225.8 98.1L213.1 103.7L203.3 110.9L197 119.4L166.7 181.6L164.3 190.8L166.1 200L171.9 208.6L181.3 216.1L193.7 221.9L208.2 225.6z" fill="#e7ebef" stroke="#6b7278" stroke-width="1.3"/><path d="M294.3 213.2L521.6 251.5L562.6 167.6L335.2 129.3z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M314 208.1L509.6 241.1L542.9 172.7L347.3 139.7z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3"/><path d="M641.1 206.1L641.6 203.6L640.8 201.1L638.7 198.9L635.6 197.1L631.7 196.1L627.4 195.8L623.2 196.2L619.4 197.5L616.5 199.3L614.6 201.6L614.1 204.1L614.9 206.6L617 208.8L620.2 210.5L624.1 211.6L628.3 211.9L632.6 211.4L636.3 210.2L639.3 208.4z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M659.9 226.1L660.5 223.5L659.6 221.1L657.6 218.8L654.4 217.1L650.5 216.1L646.2 215.7L642 216.2L638.3 217.5L635.3 219.3L633.5 221.6L633 224.1L633.8 226.6L635.9 228.8L639 230.5L642.9 231.6L647.2 231.9L651.4 231.4L655.2 230.2L658.1 228.3z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M625.9 237.1L626.4 234.6L625.6 232.1L623.5 229.9L620.4 228.2L616.5 227.1L612.2 226.8L608 227.3L604.2 228.5L601.3 230.4L599.5 232.7L599 235.2L599.8 237.7L601.9 239.9L605 241.6L608.9 242.7L613.2 243L617.4 242.5L621.2 241.3L624.1 239.4z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M607.1 217.1L607.6 214.6L606.8 212.2L604.7 209.9L601.5 208.2L597.6 207.1L593.4 206.8L589.1 207.3L585.4 208.5L582.4 210.4L580.6 212.7L580.1 215.2L580.9 217.7L583 219.9L586.2 221.6L590.1 222.7L594.3 223L598.6 222.5L602.3 221.3L605.2 219.4z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M247.6 144.8L274 149.2L269.5 158.6L285.3 161.2L279.3 173.7L263.4 171L258.8 180.3L232.4 175.9L237 166.5L221.1 163.9L227.2 151.4L243 154.1z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/><path d="M615.8 152.9L616.2 150.7L617.8 148.7L620.4 147.1L623.7 146L627.4 145.6L631.2 145.8L634.6 146.8L637.4 148.3L639.2 150.2L640 152.4L640 163.5L639.5 165.8L637.9 167.8L635.3 169.4L632 170.5L628.3 170.9L624.5 170.6L621.1 169.7L618.3 168.2L616.5 166.2L615.8 164z" fill="#7c9cbe" stroke="#6b7278" stroke-width="1.3"/><path d="M639.5 154.6L640 152.4L639.2 150.2L637.4 148.3L634.6 146.8L631.2 145.8L627.4 145.6L623.7 146L620.4 147.1L617.8 148.7L616.2 150.7L615.8 152.9L616.5 155.1L618.3 157L621.1 158.6L624.5 159.5L628.3 159.8L632 159.3L635.3 158.3L637.9 156.6z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M634.6 172.9L635.1 170.7L636.7 168.7L639.3 167.1L642.6 166L646.3 165.6L650 165.8L653.5 166.8L656.2 168.3L658.1 170.2L658.8 172.4L658.8 183.5L658.4 185.7L656.8 187.8L654.2 189.4L650.9 190.5L647.1 190.9L643.4 190.6L640 189.7L637.2 188.2L635.4 186.2L634.6 184z" fill="#7c9cbe" stroke="#6b7278" stroke-width="1.3"/><path d="M658.3 174.6L658.8 172.4L658.1 170.2L656.3 168.3L653.5 166.8L650.1 165.8L646.3 165.5L642.6 166L639.3 167.1L636.7 168.7L635.1 170.7L634.6 172.9L635.3 175.1L637.2 177L640 178.6L643.4 179.5L647.1 179.8L650.9 179.3L654.2 178.3L656.7 176.6z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M581.8 164L582.2 161.8L583.8 159.8L586.4 158.1L589.7 157.1L593.4 156.6L597.2 156.9L600.6 157.8L603.4 159.4L605.2 161.3L605.9 163.5L605.9 174.6L605.5 176.8L603.9 178.8L601.3 180.5L598 181.6L594.3 182L590.5 181.7L587.1 180.8L584.3 179.2L582.5 177.3L581.8 175.1z" fill="#7c9cbe" stroke="#6b7278" stroke-width="1.3"/><path d="M605.5 165.7L605.9 163.5L605.2 161.3L603.4 159.4L600.6 157.8L597.2 156.9L593.4 156.6L589.7 157.1L586.4 158.1L583.8 159.8L582.2 161.8L581.8 164L582.5 166.2L584.3 168.1L587.1 169.6L590.5 170.6L594.3 170.9L598 170.4L601.3 169.3L603.9 167.7z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M600.6 184L601.1 181.8L602.7 179.8L605.2 178.1L608.6 177.1L612.3 176.6L616 176.9L619.5 177.8L622.2 179.4L624.1 181.3L624.8 183.5L624.8 194.6L624.3 196.8L622.7 198.8L620.1 200.5L616.8 201.6L613.1 202L609.4 201.7L605.9 200.8L603.2 199.2L601.3 197.3L600.6 195.1z" fill="#7c9cbe" stroke="#6b7278" stroke-width="1.3"/><path d="M624.3 185.7L624.8 183.5L624.1 181.3L622.2 179.4L619.5 177.8L616 176.9L612.3 176.6L608.6 177.1L605.3 178.1L602.7 179.8L601.1 181.8L600.6 184L601.3 186.2L603.2 188.1L605.9 189.6L609.4 190.6L613.1 190.8L616.8 190.4L620.2 189.3L622.7 187.7z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M249.5 106.7L270.6 110.3L266.1 119.6L281.9 122.3L277.4 131.6L261.5 128.9L257 138.3L235.8 134.7L240.4 125.4L224.5 122.7L229 113.4L244.9 116.1z" fill="#7c9cbe" stroke="#6b7278" stroke-width="1.3"/><path d="M249.5 105.6L270.6 109.2L266.1 118.5L281.9 121.2L277.4 130.5L261.5 127.8L257 137.2L235.8 133.6L240.4 124.3L224.5 121.6L229 112.3L244.9 114.9z" fill="#7c9cbe" stroke="#7c9cbe" stroke-width="1.3"/><path d="M249.5 104.5L270.6 108.1L266.1 117.4L281.9 120.1L277.4 129.4L261.5 126.7L257 136L235.8 132.5L240.4 123.2L224.5 120.5L229 111.2L244.9 113.8z" fill="#7c9cbe" stroke="#7c9cbe" stroke-width="1.3"/><path d="M249.5 103.4L270.6 107L266.1 116.3L281.9 119L277.4 128.3L261.5 125.6L257 134.9L235.8 131.4L240.4 122L224.5 119.4L229 110L244.9 112.7z" fill="#7c9cbe" stroke="#7c9cbe" stroke-width="1.3"/><path d="M249.5 102.3L270.6 105.8L266.1 115.2L281.9 117.8L277.4 127.2L261.5 124.5L257 133.8L235.8 130.3L240.4 120.9L224.5 118.3L229 108.9L244.9 111.6z" fill="#7c9cbe" stroke="#7c9cbe" stroke-width="1.3"/><path d="M249.5 101.2L270.6 104.7L266.1 114.1L281.9 116.7L277.4 126.1L261.5 123.4L257 132.7L235.8 129.1L240.4 119.8L224.5 117.1L229 107.8L244.9 110.5z" fill="#7c9cbe" stroke="#7c9cbe" stroke-width="1.3"/><path d="M249.5 100.1L270.6 103.6L266.1 112.9L281.9 115.6L277.4 124.9L261.5 122.3L257 131.6L235.8 128L240.4 118.7L224.5 116L229 106.7L244.9 109.4z" fill="#7c9cbe" stroke="#7c9cbe" stroke-width="1.3"/><path d="M249.5 98.9L270.6 102.5L266.1 111.8L281.9 114.5L277.4 123.8L261.5 121.2L257 130.5L235.8 126.9L240.4 117.6L224.5 114.9L229 105.6L244.9 108.3z" fill="#7c9cbe" stroke="#7c9cbe" stroke-width="1.3"/><path d="M249.5 97.8L270.6 101.4L266.1 110.7L281.9 113.4L277.4 122.7L261.5 120L257 129.4L235.8 125.8L240.4 116.5L224.5 113.8L229 104.5L244.9 107.2z" fill="#7c9cbe" stroke="#7c9cbe" stroke-width="1.3"/><path d="M249.5 96.7L270.6 100.3L266.1 109.6L281.9 112.3L277.4 121.6L261.5 118.9L257 128.3L235.8 124.7L240.4 115.4L224.5 112.7L229 103.4L244.9 106z" fill="#7c9cbe" stroke="#7c9cbe" stroke-width="1.3"/><path d="M249.5 95.6L270.6 99.2L266.1 108.5L281.9 111.2L277.4 120.5L261.5 117.8L257 127.1L235.8 123.6L240.4 114.3L224.5 111.6L229 102.3L244.9 104.9z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M493 400.4L770 420.4" fill="none" stroke="#c92a2a" stroke-width="1.4"/><path d="M778 405.4L789 425.2H767z" fill="#c92a2a" stroke="#fff" stroke-width="1.5"/><path d="M778 412.6v6.1M778 421.4v1.6" stroke="#fff" stroke-width="2"/><rect x="793" y="409.4" width="58.1" height="23" rx="3" fill="#fff" stroke="#c92a2a"/><text x="800" y="425.4" fill="#222" font-size="13">3.2 mm³</text></svg>
\ No newline at end of file
```
