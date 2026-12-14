---
id: SCR-MOTION-02.CR-1
target: SCR-MOTION-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 914c032249c7
to: 5eb08c08febc
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,123 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/motion"
+@Screen(title: "camera slider — HackCAD", id: "SCR-MOTION-02", device: .fit, chrome: "none")
+
+struct PopupRow: View {
+  var line: String
+  var on: Bool = false
+  var body: some View { HStack { Text(line); Spacer() }.padding(.horizontal, 10).padding(.vertical, 4).frame(maxWidth: .infinity).border(on ? .blue : .clear, width: on ? 2 : 1) }
+}
+
+VStack(alignment: .leading, spacing: 14) {
+  Titled(title: "camera slider") {
+    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Gear pair", hint: "Drag the pinion to turn the table") tools: {
+      AssemblyTools(on: "Links ▾")
+    } left: {
+      Label("Assembly tree")
+      TreeWidget {
+        TreeWidgetItem("Rail") { ProcessChip(process: "cut") }
+        TreeWidgetItem("End plate × 2") { ProcessChip(process: "print") }
+        TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
+        TreeWidgetItem("Pinion 20T") { ProcessChip(process: "print", on: true) }.selected()
+        TreeWidgetItem("Pan gear 60T") { ProcessChip(process: "print") }
+        TreeWidgetItem("Pan table") { ProcessChip(process: "print") }
+        TreeWidgetItem("Camera envelope · reference")
+      }
+      .frame(maxHeight: .infinity)
+      Label("Joints")
+      VStack(alignment: .leading, spacing: 2) {
+        JointRow(mark: "slider", name: "Carriage on Rail", detail: "Slider · 0 to 500 mm")
+        JointRow(mark: "revolute", name: "Pinion on Carriage", detail: "Revolute · No limit")
+        JointRow(mark: "revolute", name: "Pan table on Carriage", detail: "Revolute · −45° to 45°")
+        JointRow(mark: "cylindrical", name: "Belt drive", detail: "Link · 40 mm per turn")
+        JointRow(mark: "revolute", name: "Gear pair", detail: "Link · 3 : 1", selected: true)
+      }
+      .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
+    } viewport: {
+      ZStack(alignment: .topLeading) {
+        Viewport(picture: "SCR-MOTION-02/viewport.svg", cube: "shared/cube-iso.svg")
+        HStack(alignment: .top, spacing: 6) {
+          VStack(alignment: .leading, spacing: 0) { PopupRow(line: "Gear pair"); PopupRow(line: "Belt drive"); PopupRow(line: "Lead screw"); PopupRow(line: "Rack and pinion") }
+            .frame(width: 140).background(.surface).border(.separator).id("E1")
+          Callout(1)
+        }
+        .padding(.leading, 33)
+        HStack(alignment: .top, spacing: 6) {
+          VStack(alignment: .leading, spacing: 0) { PopupRow(line: "Drive this gear  ▸", on: true) }.frame(width: 140).background(.surface).border(.separator)
+          VStack(alignment: .leading, spacing: 6) {
+            VStack(spacing: 0) { PopupRow(line: "NEMA 17", on: true); PopupRow(line: "N20 motor") }.frame(width: 160)
+            HStack(spacing: 6) { Text("Slot length"); LineEdit("±1.5 mm").frame(width: 76) }
+          }
+          .padding(6).frame(width: 176).background(.surface).border(.separator)
+          Callout(7)
+        }
+        .id("E7").padding(.leading, 330).padding(.top, 430)
+      }
+    } right: {
+      VBoxLayout(alignment: .leading, spacing: 11) {
+        HStack(spacing: 8) { Text("Gear pair").bold(); Callout(2) }
+        VStack(alignment: .leading, spacing: 6) {
+          FormLayout {
+            FormRow("Driver:") { LineEdit("Pinion 20T").frame(width: 190) }
+            FormRow("Driven:") { LineEdit("Pan gear 60T").frame(width: 190) }
+            FormRow("Ratio:") { LineEdit("3 : 1").frame(width: 190) }
+          }
+          CheckBox("Reverse direction")
+        }
+        .id("E2")
+        HStack(spacing: 6) { PushButton("Check mesh").id("E6"); Callout(6) }
+        Text("✓ No tooth collisions in a full turn").foregroundStyle(.green)
+        Separator()
+        HStack(spacing: 8) { Text("For the firmware").bold(); Callout(3) }
+        VStack(alignment: .leading, spacing: 6) {
+          Text("26.67 steps per degree").bold()
+          HStack(spacing: 6) { Label("Microstepping"); ComboBox(items: ["1/8", "1/16", "1/32"], currentText: "1/16").frame(width: 80) }
+        }
+        .id("E3")
+        Separator()
+        HStack(spacing: 8) { Text("Drive").bold(); Callout(4) }
+        VStack(alignment: .leading, spacing: 8) {
+          HStack(spacing: 6) { Label("Motor").frame(width: 50); Text("NEMA 17") }
+          HStack(spacing: 6) { Label("Speed").frame(width: 50); LineEdit("60 rpm").frame(width: 90); Text("from the part").foregroundStyle(.secondary) }
+          HStack(spacing: 6) { Label("Turn").frame(width: 50); Dial(value: 45, maximum: 360, notchesVisible: true); LineEdit("45°").frame(width: 70) }
+        }
+        .id("E4")
+        Spacer()
+        PanelEnd()
+      }
+      .padding(6).frame(maxHeight: .infinity)
+    } history: {
+      Step(label: "Carriage"); Step(label: "Belt drive"); Step(label: "Gear pair", state: "active"); Step(label: "Pan table"); RollbackBar()
+    }
+  }
+  HStack(alignment: .top, spacing: 16) {
+    OtherState(when: "A lead screw link with several screws (cast side plate project)", width: 640) {
+      HStack(alignment: .top, spacing: 14) {
+        Image("SCR-MOTION-02/screws.svg").frame(width: 330, height: 200)
+        VStack(alignment: .leading, spacing: 9) {
+          Text("Lead screw").bold()
+          Text("Screws: left and right"); Text("8 mm per turn")
+          HStack(spacing: 6) { CheckBox("Drive together", checked: true).id("E5"); Callout(5) }
+          Separator()
+          Text("For the firmware").bold(); Text("400 steps per mm")
+        }
+        .frame(maxWidth: .infinity)
+      }
+    }
+    OtherState(when: "A motor dragged near the end of a rail", width: 764) {
+      HStack(alignment: .top, spacing: 14) {
+        Image("SCR-MOTION-02/snap.svg").resizable().frame(width: 416, height: 200)
+        VStack(alignment: .leading, spacing: 9) {
+          HStack(spacing: 8) { Text("NEMA 17").bold(); Callout(8) }
+          HStack(spacing: 8) { Label("Belt side"); RadioButton("Front"); RadioButton("Back", checked: true) }
+          HStack(spacing: 8) { Label("From the rail end"); LineEdit("32 mm").frame(width: 84) }
+          HStack(spacing: 8) { Label("From the rail centre"); LineEdit("64 mm").frame(width: 84) }
+        }
+        .frame(maxWidth: .infinity)
+      }
+      .id("E8")
+    }
+  }
+}
+.padding(4)
--- /dev/null
+++ b/screws.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 330 200" width="330" height="200" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="330" height="200" fill="#f7f8fa"/><path d="M34 150L46.5 153.4L46.5 131.1L34 127.7z" fill="#c5c9ce" stroke="#6b7278" stroke-width="1.3"/><path d="M46.5 153.4L158.1 62.6L158.1 40.4L46.5 131.1z" fill="#adb1b6" stroke="#6b7278" stroke-width="1.3"/><path d="M34 127.7L46.5 131.1L158.1 40.4L145.6 37z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3"/><path d="M31.2 130.4L151.8 32.3" fill="none" stroke="#1f6fd0" stroke-width="4"/><path d="M23.3 139L37 142.7L37 128.7L23.3 125z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M37 142.7L44.9 136.2L44.9 122.2L37 128.7z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M23.3 125L37 128.7L44.9 122.2L31.2 118.5z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M83.7 84.6L101.2 89.4L101.2 48L83.7 43.3z" fill="#d4d7db" stroke="#6b7278" stroke-width="1.3"/><path d="M101.2 89.4L122.8 71.8L122.8 30.5L101.2 48z" fill="#babec1" stroke="#6b7278" stroke-width="1.3"/><path d="M83.7 43.3L101.2 48L122.8 30.5L105.3 25.7z" fill="#e4e8ec" stroke="#6b7278" stroke-width="1.3"/><path d="M106.6 62.7L223.2 94.3L223.2 76.5L106.6 44.9z" fill="#d4d7db" stroke="#6b7278" stroke-width="1.3"/><path d="M223.2 94.3L234 85.5L234 67.7L223.2 76.5z" fill="#babec1" stroke="#6b7278" stroke-width="1.3"/><path d="M106.6 44.9L223.2 76.5L234 67.7L117.4 36.1z" fill="#e4e8ec" stroke="#6b7278" stroke-width="1.3"/><path d="M168.1 186.3L180.5 189.7L180.5 167.5L168.1 164.1z" fill="#c5c9ce" stroke="#6b7278" stroke-width="1.3"/><path d="M180.5 189.7L292.1 99L292.1 76.7L180.5 167.5z" fill="#adb1b6" stroke="#6b7278" stroke-width="1.3"/><path d="M168.1 164.1L180.5 167.5L292.1 76.7L279.7 73.3z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3"/><path d="M165.3 166.7L285.9 68.7" fill="none" stroke="#1f6fd0" stroke-width="4"/><path d="M157.4 175.3L171.1 179L171.1 165L157.4 161.3z" fill="#525c65" stroke="#6b7278" stroke-width="1.3"/><path d="M171.1 179L179 172.6L179 158.6L171.1 165z" fill="#485159" stroke="#6b7278" stroke-width="1.3"/><path d="M157.4 161.3L171.1 165L179 158.6L165.3 154.9z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M217.8 121L235.2 125.7L235.2 84.4L217.8 79.6z" fill="#d4d7db" stroke="#6b7278" stroke-width="1.3"/><path d="M235.2 125.7L256.8 108.1L256.8 66.8L235.2 84.4z" fill="#babec1" stroke="#6b7278" stroke-width="1.3"/><path d="M217.8 79.6L235.2 84.4L256.8 66.8L239.4 62.1z" fill="#e4e8ec" stroke="#6b7278" stroke-width="1.3"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/snap.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 520 250" width="520" height="250" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="520" height="250" fill="#f7f8fa"/><path d="M73.9 106.5L134.3 122.1L134.3 76L73.9 60.4z" fill="#83acdb" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="6 3" fill-opacity="0.6"/><path d="M134.3 122.1L163.8 90.1L163.8 44L134.3 76z" fill="#7397c1" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="6 3" fill-opacity="0.6"/><path d="M73.9 60.4L134.3 76L163.8 44L103.4 28.4z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="6 3" fill-opacity="0.6"/><path d="M106.2 32.3L107.4 30.2L109.7 28.5L112.9 27.2L116.7 26.5L120.7 26.5L124.5 27.1L127.8 28.3L130.2 30L131.5 32L131.6 34.1L131.6 53.1L130.4 55.2L128.1 56.9L124.9 58.2L121.1 58.9L117.1 58.9L113.3 58.3L110 57.1L107.6 55.4L106.3 53.4L106.2 51.2z" fill="#7094bc" stroke="#1f6fd0" stroke-width="1.6" stroke-dasharray="4 2" fill-opacity="0.8"/><path d="M130.4 36.2L131.5 34.1L131.5 32L130.2 30L127.8 28.3L124.5 27.1L120.7 26.5L116.6 26.5L112.9 27.2L109.7 28.5L107.4 30.2L106.2 32.3L106.3 34.4L107.6 36.4L110 38.1L113.3 39.3L117.1 39.9L121.1 39.9L124.9 39.2L128.1 37.9z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6" stroke-dasharray="4 2" fill-opacity="0.8"/><path d="M106 155.2L415.2 235.2L415.2 208L106 128.1z" fill="#c5c9ce" stroke="#6b7278" stroke-width="1.3"/><path d="M415.2 235.2L443.2 204.7L443.2 177.5L415.2 208z" fill="#adb1b6" stroke="#6b7278" stroke-width="1.3"/><path d="M106 128.1L415.2 208L443.2 177.5L134 97.6z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3"/><path d="M106 141.7L415.2 221.6" fill="none" stroke="#8b939b" stroke-width="4"/><path d="M120 112.9L62.5 98" fill="none" stroke="#444" stroke-width="1"/><path d="M101.8 132.7L83.5 152.5" fill="none" stroke="#444" stroke-width="1"/><path d="M74 101L37.5 140.6" fill="none" stroke="#444" stroke-width="1"/><path d="M89.1 146.4L43.1 134.5" fill="none" stroke="#444" stroke-width="1.3"/><path d="M40.2 133.7L48.8 140.6L51.1 131.9z" fill="#444"/><path d="M92 147.1L83.4 140.3L81.2 149z" fill="#444"/><rect x="37.4" y="152.4" width="45.5" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="60.1" y="168.4" fill="#222" font-size="13" text-anchor="middle">32 mm</text><path d="M118.9 52.2L277.1 93.1" fill="none" stroke="#444" stroke-width="1" stroke-dasharray="4 3"/><path d="M220.7 138.9L265.6 90.1" fill="none" stroke="#444" stroke-width="1.3"/><path d="M267.6 87.9L257.5 92.3L264.1 98.3z" fill="#444"/><path d="M218.6 141.1L228.7 136.7L222.1 130.7z" fill="#444"/><rect x="271" y="86.8" width="45.5" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="293.7" y="102.8" fill="#222" font-size="13" text-anchor="middle">64 mm</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M95 430L482.1 565.3L482.1 544.6L95 409.4z" fill="#91b5dd" stroke="#6b7278" stroke-width="1.3"/><path d="M482.1 565.3L735 339L735 318.3L482.1 544.6z" fill="#7f9fc3" stroke="#6b7278" stroke-width="1.3"/><path d="M95 409.4L482.1 544.6L735 318.3L347.9 183z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M209.7 383.8L211.2 381.6L211.1 379.2L209.4 377.1L206.3 375.5L202.4 374.6L198.1 374.7L194.3 375.7L191.4 377.4L189.9 379.6L190.1 381.9L191.8 384.1L194.9 385.7L198.8 386.5L203 386.4L206.8 385.5z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M491.3 482.1L492.8 479.9L492.6 477.6L490.9 475.4L487.8 473.8L483.9 473L479.7 473.1L475.9 474L473 475.8L471.5 478L471.6 480.3L473.3 482.5L476.4 484.1L480.3 484.9L484.6 484.8L488.4 483.9z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M357.1 251.9L358.6 249.7L358.4 247.4L356.7 245.2L353.6 243.6L349.7 242.8L345.5 242.8L341.6 243.8L338.8 245.5L337.3 247.7L337.4 250.1L339.1 252.2L342.2 253.8L346.1 254.7L350.3 254.6L354.2 253.6z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M638.6 350.3L640.1 348.1L640 345.7L638.3 343.6L635.2 342L631.2 341.1L627 341.2L623.2 342.2L620.3 343.9L618.8 346.1L619 348.5L620.7 350.6L623.7 352.2L627.7 353L631.9 353L635.7 352z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M343.9 330.2L344.1 328.4L345.1 322.8L345.6 321L347.8 315.4L348.6 313.6L351.8 308.2L352.9 306.5L357.1 301.3L358.5 299.6L363.7 294.7L365.4 293.2L371.4 288.5L373.5 287.1L380.3 282.9L382.6 281.6L390.2 277.8L392.7 276.6L401 273.3L403.7 272.3L412.6 269.4L415.5 268.6L424.8 266.3L427.8 265.6L437.6 263.9L440.7 263.4L450.7 262.2L453.9 261.9L464.1 261.3L467.3 261.2L477.5 261.2L480.8 261.3L490.9 261.9L494.1 262.2L504.2 263.4L507.3 263.9L517 265.6L520 266.3L529.4 268.6L532.3 269.4L541.1 272.3L543.8 273.3L552.1 276.6L554.6 277.8L562.2 281.6L564.5 282.9L571.4 287.1L573.4 288.5L579.4 293.2L581.2 294.7L586.3 299.6L587.8 301.3L591.9 306.5L593.1 308.2L596.3 313.6L597.1 315.4L599.2 321L599.7 322.8L600.8 328.4L601 330.2L601 363.5L600.8 365.3L599.7 371L599.2 372.8L597.1 378.4L596.3 380.1L593.1 385.6L591.9 387.2L587.8 392.5L586.3 394.1L581.2 399.1L579.4 400.6L573.4 405.2L571.4 406.6L564.5 410.9L562.2 412.1L554.6 416L552.1 417.1L543.8 420.5L541.1 421.4L532.3 424.3L529.4 425.1L520 427.5L517 428.1L507.3 429.9L504.2 430.4L494.1 431.5L490.9 431.8L480.8 432.4L477.5 432.5L467.3 432.5L464.1 432.4L453.9 431.8L450.7 431.5L440.7 430.4L437.6 429.9L427.8 428.1L424.8 427.5L415.5 425.1L412.6 424.3L403.7 421.4L401 420.5L392.7 417.1L390.2 416L382.6 412.1L380.3 410.9L373.5 406.6L371.4 405.2L365.4 400.6L363.7 399.1L358.5 394.1L357.1 392.5L352.9 387.2L351.8 385.6L348.6 380.1L347.8 378.4L345.6 372.8L345.1 371L344.1 365.3L343.9 363.5z" fill="#b8bcbf" stroke="#6b7278" stroke-width="1.3"/><path d="M359 353.8L355.1 356.3L351.8 358L352.9 359.7L357.4 359.7L363.4 360.2L363.5 360.3L360.1 363.1L357.1 365L358.5 366.6L363 366.3L369 366.4L369.2 366.5L366.3 369.5L363.7 371.5L365.4 373L369.8 372.5L375.8 372.3L376 372.4L373.7 375.5L371.4 377.7L373.5 379.1L377.8 378.3L383.7 377.7L383.8 377.8L382.1 381L380.3 383.3L382.6 384.6L386.7 383.6L392.5 382.6L392.7 382.7L391.6 386L390.2 388.4L392.7 389.6L396.6 388.3L402.2 387L402.4 387.1L401.9 390.5L401 392.9L403.7 393.9L407.4 392.5L412.7 390.9L412.9 390.9L413 394.3L412.6 396.8L415.5 397.6L418.8 395.9L423.8 394L424 394.1L424.8 397.4L424.8 399.9L427.8 400.6L430.9 398.7L435.4 396.5L435.7 396.6L437.1 399.9L437.6 402.4L440.7 402.8L443.4 400.8L447.5 398.4L447.7 398.4L449.7 401.6L450.7 404L453.9 404.3L456.2 402.1L459.8 399.5L460.1 399.5L462.7 402.5L464.1 404.9L467.3 405L469.2 402.7L472.3 399.8L472.6 399.8L475.7 402.7L477.5 405L480.8 404.9L482.2 402.5L484.8 399.5L485 399.5L488.7 402.1L491 404.3L494.1 404L495.1 401.6L497.1 398.4L497.4 398.4L501.5 400.8L504.2 402.8L507.3 402.4L507.8 399.9L509.2 396.6L509.4 396.5L514 398.7L517 400.6L520 399.9L520.1 397.4L520.8 394.1L521.1 394L526 395.9L529.4 397.6L532.3 396.8L531.8 394.3L532 390.9L532.2 390.9L537.5 392.5L541.1 393.9L543.8 392.9L542.9 390.5L542.5 387.1L542.7 387L548.2 388.3L552.1 389.6L554.6 388.4L553.3 386L552.2 382.7L552.4 382.6L558.1 383.6L562.2 384.6L564.5 383.3L562.7 381L561 377.8L561.2 377.7L567.1 378.3L571.4 379.1L573.4 377.7L571.2 375.5L568.9 372.4L569 372.3L575 372.5L579.4 373L581.2 371.5L578.6 369.5L575.7 366.5L575.8 366.4L581.8 366.3L586.3 366.6L587.8 365L584.8 363.1L581.4 360.3L581.5 360.2L587.4 359.7L591.9 359.7L593.1 358L589.8 356.3L585.9 353.8L585.9 353.7L591.8 352.9L596.3 352.6L597.1 350.9L593.5 349.4L589.1 347L589.2 346.9L594.8 345.8L599.2 345.3L599.7 343.5L595.9 342.2L591.1 340.2L591.1 340L596.5 338.6L600.8 337.8L601 336L596.9 334.9L591.7 333.2L591.7 333L596.9 331.3L601 330.2L600.8 328.4L596.5 327.6L591.1 326.2L591.1 326.1L595.9 324L599.7 322.7L599.2 321L594.8 320.4L589.2 319.3L589.1 319.2L593.5 316.9L597.1 315.4L596.3 313.6L591.8 313.3L585.9 312.6L585.9 312.4L589.8 309.9L593.1 308.2L591.9 306.5L587.4 306.5L581.5 306L581.4 305.9L584.8 303.1L587.8 301.3L586.3 299.6L581.8 299.9L575.8 299.8L575.7 299.7L578.6 296.7L581.2 294.7L579.4 293.2L575 293.7L569 293.9L568.9 293.8L571.2 290.7L573.4 288.5L571.4 287.1L567.1 287.9L561.2 288.5L561 288.4L562.7 285.2L564.5 282.9L562.2 281.6L558.1 282.6L552.4 283.6L552.2 283.5L553.3 280.2L554.6 277.8L552.1 276.6L548.2 277.9L542.7 279.2L542.5 279.1L542.9 275.7L543.8 273.3L541.1 272.3L537.5 273.7L532.2 275.4L532 275.3L531.8 271.9L532.3 269.4L529.4 268.6L526 270.3L521.1 272.2L520.8 272.1L520.1 268.8L520 266.3L517 265.6L514 267.5L509.4 269.7L509.2 269.6L507.8 266.4L507.3 263.9L504.2 263.4L501.5 265.4L497.4 267.9L497.1 267.8L495.1 264.7L494.1 262.2L491 261.9L488.7 264.1L485 266.8L484.8 266.7L482.2 263.7L480.8 261.3L477.5 261.2L475.7 263.5L472.6 266.4L472.3 266.4L469.2 263.5L467.3 261.2L464.1 261.3L462.7 263.7L460.1 266.7L459.8 266.8L456.2 264.1L453.9 261.9L450.7 262.2L449.7 264.7L447.7 267.8L447.5 267.9L443.4 265.4L440.7 263.4L437.6 263.9L437.1 266.4L435.7 269.6L435.4 269.7L430.9 267.5L427.8 265.6L424.8 266.3L424.8 268.8L424 272.1L423.8 272.2L418.8 270.3L415.5 268.6L412.6 269.4L413 271.9L412.9 275.3L412.7 275.4L407.4 273.7L403.7 272.3L401 273.3L401.9 275.7L402.4 279.1L402.2 279.2L396.6 277.9L392.7 276.6L390.2 277.8L391.6 280.2L392.7 283.5L392.5 283.6L386.7 282.6L382.6 281.6L380.3 282.9L382.1 285.2L383.8 288.4L383.7 288.5L377.8 287.9L373.5 287.1L371.4 288.5L373.7 290.7L376 293.8L375.8 293.9L369.8 293.7L365.4 293.2L363.7 294.7L366.3 296.7L369.2 299.7L369 299.8L363 299.9L358.5 299.6L357.1 301.3L360.1 303.1L363.5 305.9L363.4 306L357.4 306.5L352.9 306.5L351.8 308.2L355.1 309.9L359 312.4L358.9 312.6L353.1 313.3L348.6 313.6L347.8 315.4L351.4 316.9L355.7 319.2L355.7 319.3L350 320.4L345.6 321L345.1 322.7L349 324L353.8 326.1L353.8 326.2L348.3 327.6L344 328.4L343.9 330.2L348 331.3L353.1 333L353.1 333.2L348 334.9L343.9 336L344 337.8L348.3 338.6L353.8 340L353.8 340.2L349 342.2L345.1 343.5L345.6 345.3L350 345.8L355.7 346.9L355.7 347L351.4 349.4L347.8 350.9L348.6 352.6L353.1 352.9L358.9 353.7z" fill="#e7ebef" stroke="#6b7278" stroke-width="1.3"/><path d="M360.4 313.7L361.9 305.6L365.3 297.6L370.5 289.9L377.4 282.7L386 276.1L396 270.1L407.4 264.9L419.8 260.6L433.2 257.2L447.2 254.8L461.7 253.5L476.3 253.3L490.9 254.1L505.2 256L518.9 258.9L531.8 262.8L543.7 267.6L554.4 273.2L563.6 279.5L571.4 286.5L577.4 294L581.6 301.8L584 309.9L584.4 318.1L584.4 335.3L582.9 343.4L579.6 351.4L574.4 359.1L567.5 366.3L558.9 373L548.8 378.9L537.5 384.1L525 388.4L511.7 391.8L497.6 394.2L483.2 395.5L468.5 395.7L453.9 394.9L439.7 393L426 390.1L413.1 386.2L401.1 381.5L390.5 375.8L381.2 369.5L373.5 362.5L367.5 355.1L363.2 347.2L360.9 339.1L360.4 330.9z" fill="#7c9cbe" stroke="#6b7278" stroke-width="1.3"/><path d="M567.4 349.1L574.4 341.9L579.6 334.2L582.9 326.2L584.4 318.1L584 309.9L581.6 301.8L577.4 294L571.4 286.5L563.6 279.5L554.4 273.2L543.7 267.6L531.8 262.8L518.9 258.9L505.2 256L490.9 254.1L476.3 253.3L461.7 253.5L447.2 254.9L433.2 257.2L419.8 260.6L407.4 264.9L396 270.1L386 276L377.4 282.7L370.5 289.9L365.3 297.6L361.9 305.6L360.4 313.7L360.9 321.9L363.2 330L367.5 337.8L373.5 345.3L381.2 352.3L390.5 358.6L401.2 364.3L413 369L426 372.9L439.7 375.8L453.9 377.7L468.5 378.5L483.2 378.3L497.6 377L511.7 374.6L525 371.2L537.5 366.9L548.8 361.7L558.9 355.8z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M490 322.1L492.3 319.3L493.2 316.3L492.6 313.3L490.7 310.5L487.6 308L483.4 306.1L478.5 304.8L473.1 304.3L467.8 304.6L462.7 305.7L458.3 307.4L454.8 309.8L452.6 312.5L451.7 315.5L452.2 318.5L454.1 321.4L457.2 323.8L461.4 325.7L466.4 327L471.7 327.5L477.1 327.2L482.2 326.1L486.6 324.4z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M268.9 360.8L270.6 354.8L271.7 353L276.6 347.6L278.7 346L286.3 341.7L289.1 340.6L298.8 337.8L302.1 337.2L312.8 336.3L316.3 336.3L327 337.2L330.3 337.8L340 340.6L342.8 341.7L350.4 346L352.5 347.6L357.4 353L358.5 354.8L360.2 360.8L360.2 390.3L358.5 396.3L357.4 398.1L352.5 403.5L350.4 405.1L342.8 409.4L340 410.5L330.3 413.3L327 413.9L316.3 414.8L312.8 414.8L302.1 413.9L298.8 413.3L289.1 410.5L286.3 409.4L278.7 405.1L276.6 403.5L271.7 398.1L270.6 396.3L268.9 390.3z" fill="#9cafc4" stroke="#1f6fd0" stroke-width="1.6"/><path d="M350.4 358.6L354.9 356.4L358.5 354.8L357.4 353L352.9 352.9L347 352.6L346.9 352.5L349.9 349.7L352.5 347.6L350.4 346L346.1 346.7L340.3 347.5L340.1 347.4L341.5 344.1L342.8 341.7L340 340.6L336.2 342L331.1 343.7L330.9 343.7L330.4 340.4L330.3 337.8L327 337.2L324.2 339.2L320.3 341.7L320.1 341.7L317.8 338.7L316.3 336.3L312.8 336.3L311.3 338.7L309 341.7L308.8 341.7L304.9 339.2L302.1 337.2L298.8 337.8L298.7 340.4L298.2 343.7L298 343.7L292.9 342L289.1 340.6L286.3 341.7L287.6 344.1L289 347.4L288.8 347.5L283 346.7L278.7 346L276.6 347.6L279.2 349.7L282.2 352.5L282.1 352.6L276.2 352.9L271.7 353L270.6 354.8L274.2 356.4L278.7 358.6L278.7 358.7L273.2 360L268.9 360.8L268.9 362.8L273.2 363.6L278.7 364.9L278.7 365L274.2 367.2L270.6 368.8L271.7 370.6L276.2 370.7L282.1 371L282.2 371.1L279.2 373.9L276.6 376L278.7 377.6L283 376.9L288.8 376.1L289 376.2L287.6 379.4L286.3 381.9L289.1 383L292.9 381.6L298 379.9L298.2 379.9L298.7 383.2L298.8 385.8L302.1 386.4L304.9 384.4L308.8 381.8L309 381.9L311.3 384.9L312.8 387.3L316.3 387.3L317.8 384.9L320.1 381.9L320.3 381.8L324.2 384.4L327 386.4L330.3 385.8L330.4 383.2L330.9 379.9L331.1 379.9L336.2 381.6L340 383L342.8 381.9L341.5 379.4L340.1 376.2L340.3 376.1L346.1 376.9L350.4 377.6L352.5 376L349.9 373.9L346.9 371.1L347 371L352.9 370.7L357.4 370.6L358.5 368.8L354.9 367.2L350.4 365L350.4 364.9L355.9 363.6L360.2 362.8L360.2 360.8L355.9 360L350.4 358.7z" fill="#c3dbf6" stroke="#1f6fd0" stroke-width="1.6"/><path d="M323.3 364.9L324.7 363L324.8 361L323.7 359.1L321.5 357.5L318.4 356.4L314.9 356L311.3 356.3L308.2 357.2L305.8 358.7L304.4 360.6L304.3 362.6L305.4 364.5L307.6 366.1L310.7 367.2L314.2 367.6L317.8 367.3L320.9 366.4z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><g opacity=".45"><path d="M272.7 324.8L540.2 418.2L540.2 260L272.7 166.5z" fill="#c0c5c9" stroke="#59636d" stroke-width="1.3"/><path d="M540.2 418.2L680.9 292.3L680.9 134L540.2 260z" fill="#a9adb1" stroke="#59636d" stroke-width="1.3"/><path d="M272.7 166.5L540.2 260L680.9 134L413.5 40.6z" fill="#cfd4d9" stroke="#59636d" stroke-width="1.3"/><path d="M304.4 297.1L305.4 286.1L308.4 276.1L313.4 267.5L320 260.5L355.2 229L363.5 223.8L373 220.6L383.6 219.5L394.8 220.5L406.4 223.6L418.1 228.6L429.3 235.5L439.9 244L449.4 253.9L457.7 264.8L464.4 276.5L469.3 288.5L472.3 300.6L473.3 312.3L472.3 323.3L469.3 333.2L464.4 341.9L457.7 348.9L422.5 380.3L414.2 385.5L404.7 388.7L394.1 389.8L382.9 388.9L371.3 385.8L359.6 380.7L348.4 373.9L337.8 365.4L328.3 355.5L320 344.5L313.4 332.9L308.4 320.8L305.4 308.8z" fill="#a5a9ad" stroke="#59636d" stroke-width="1.3"/><path d="M438.1 343.8L437.1 332.1L434.1 320L429.2 308L422.5 296.3L414.2 285.4L404.7 275.5L394.1 267L382.9 260.1L371.3 255.1L359.7 252L348.4 251L337.8 252.1L328.3 255.3L320 260.5L313.4 267.5L308.4 276.1L305.4 286.1L304.4 297.1L305.4 308.8L308.4 320.8L313.4 332.9L320 344.5L328.3 355.5L337.8 365.4L348.4 373.9L359.7 380.7L371.3 385.8L382.9 388.9L394.1 389.8L404.7 388.7L414.2 385.5L422.5 380.3L429.2 373.3L434.1 364.7L437.1 354.8z" fill="#cfd4d9" stroke="#59636d" stroke-width="1.3"/></g><rect x="496.1" y="102.5" width="177.7" height="22.5" rx="3" fill="#fff" stroke="none"/><text x="584.9" y="118" fill="#4a5157" font-size="12.5" text-anchor="middle">Camera envelope · reference</text><rect x="115.3" y="427.9" width="152.7" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="191.6" y="443.9" fill="#222" font-size="13" text-anchor="middle">Pinion 45° → table 15°</text><path d="M231.6 425.9L280.2 366.2" fill="none" stroke="#1f6fd0" stroke-width="1.3"/><path d="M252.9 353.5L252.3 357.1L252.5 360.8L253.2 364.4L254.7 367.9L256.8 371.4L259.6 374.7L262.9 377.8L266.9 380.7L271.3 383.4L276.2 385.8L281.6 387.9" fill="none" stroke="#1f6fd0" stroke-width="2.4"/><path d="M276.2 385.8L281.6 387.9" fill="none" stroke="#1f6fd0" stroke-width="2.4"/><path d="M284.4 389L276.6 381.1L273.4 389.5z" fill="#1f6fd0"/></svg>
\ No newline at end of file
```
