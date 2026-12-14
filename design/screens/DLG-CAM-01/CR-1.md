---
id: DLG-CAM-01.CR-1
target: DLG-CAM-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: e9dfda184d90
to: d4997aad47ed
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,76 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/cam"
+@Screen(title: "castframe — HackCAD", id: "DLG-CAM-01", device: .wide)
+
+AppWindow(tab: "CAM", type: "Machining", units: "mm · 0.01", selected: "1 face selected", hint: "Click the face that sits in the jaws") tools: {
+  CamTools(on: "Job setup")
+} left: {
+  Label("Job").bold()
+  VStack(alignment: .leading, spacing: 8) {
+    Text("No job yet. A job tells HackCAD which machine and blank you are using.").foregroundStyle(.secondary)
+    Spacer()
+  }
+  .padding(8).frame(maxWidth: .infinity, maxHeight: .infinity, alignment: .leading).background(.surface).border(.separator)
+} viewport: {
+  ZStack(alignment: .bottomTrailing) {
+    Viewport(picture: "DLG-CAM-01/vise.svg", cube: "shared/cube-iso.svg")
+    HStack(spacing: 8) {
+      Callout(5)
+      Text("The point on your blank where you touch off the bit. The machine measures everything from here.")
+        .padding(8).frame(width: 290).background(.surface).border(.separator).id("E5").ref("F-CAM-1.AC2")
+    }
+    .padding(.trailing, 8).padding(.bottom, 96)
+  }
+} right: {
+  Label("Job setup")
+  VBoxLayout(alignment: .leading, spacing: 9) {
+    HStack(spacing: 6) { Text("Machine").bold(); Callout(1) }
+    ComboBox(items: ["Shapeoko 3 XL · Ready", "New machine"], currentText: "Shapeoko 3 XL · Ready").id("E1")
+    HStack(spacing: 6) { Text("Stock").bold(); Callout(2) }
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 6) { RadioButton("Part + margin"); LineEdit("5 mm").disabled().frame(width: 70) }
+      RadioButton("From the stock library")
+      RadioButton("As-cast body", checked: true)
+    }
+    .id("E2")
+    HStack(spacing: 6) {
+      VStack { GreenLine(text: "200 × 140 mm · travel 812 × 406 mm") }.frame(maxWidth: .infinity).id("E3").ref("F-CAM-1.AC3")
+      Callout(3)
+    }
+    HStack(spacing: 6) { Text("Workholding").bold(); Callout(6) }
+    VStack(alignment: .leading, spacing: 6) {
+      RadioButton("Spoilboard and clamps")
+      RadioButton("Vise with soft jaws", checked: true)
+      RadioButton("Tape")
+      Text("Click the face that sits in the jaws").foregroundStyle(.secondary)
+      Text("✓ 1 face").bold()
+    }
+    .id("E6")
+    HStack(spacing: 6) {
+      VStack { GreenLine(text: "The jaws have enough contact") }.frame(maxWidth: .infinity).id("E7").ref("F-CAM-4.AC4")
+      Callout(7)
+    }
+    HStack(spacing: 6) { Text("Zero").bold(); Callout(4) }
+    HStack(alignment: .center, spacing: 16) {
+      VStack(alignment: .leading, spacing: 8) { RadioButton("Top", checked: true); RadioButton("Bottom") }
+      VStack(spacing: 3) {
+        Text("back").font(.caption).foregroundStyle(.secondary)
+        VStack(spacing: 5) {
+          HStack(spacing: 12) { RadioButton(""); RadioButton(""); RadioButton("") }
+          HStack(spacing: 12) { RadioButton(""); RadioButton("", checked: true); RadioButton("") }
+          HStack(spacing: 12) { RadioButton(""); RadioButton(""); RadioButton("") }
+        }
+        .padding(8).background(.surface).border(.blue)
+        Text("front").font(.caption).foregroundStyle(.secondary)
+      }
+    }
+    .id("E4")
+    Spacer()
+    HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Create job", default: true).id("E8"); Callout(8) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Outline"); Step(label: "Rim and rib"); Step(label: "Wheel holes"); Step(label: "Bearing bore"); Step(label: "Pattern"); Step(label: "As-cast body")
+  RollbackBar()
+}
--- /dev/null
+++ b/vise.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M476 271.2L760.9 435.8L760.9 341.8L476 177.2z" fill="#9aa2aa" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M760.9 435.8L813.8 405.2L813.8 311.2L760.9 341.8z" fill="#868f98" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M476 177.2L760.9 341.8L813.8 311.2L528.9 146.7z" fill="#b5bcc3" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M577.7 541.5L781.2 424L781.2 391.1L577.7 508.6z" fill="#aeb6bd" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M170.7 353.5L496.3 541.5L508.2 546.8L522.1 550.1L537 551.2L551.9 550.1L565.8 546.8L577.7 541.5L781.2 424L787.7 419.6L792.7 414.5L796.1 409.1L797.9 403.4L797.9 370.5L796.1 376.2L792.7 381.6L787.7 386.7L781.2 391.1L577.7 508.6L565.8 513.9L551.9 517.2L537 518.3L522.1 517.2L508.2 513.9L496.3 508.6L170.7 320.6L161.6 313.7L155.8 305.7L153.8 297.1L155.8 288.5L155.8 321.4L153.8 330L155.8 338.6L161.6 346.6z" fill="#b4bcc4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M496.3 508.6L508.2 513.9L522.1 517.2L537 518.3L551.9 517.2L565.8 513.9L577.7 508.6L781.2 391.1L790.4 384.2L796.1 376.2L798.1 367.6L796.1 359L790.4 351L781.2 344.1L455.6 156.1L443.7 150.8L429.8 147.5L414.9 146.4L400 147.5L386.1 150.8L374.2 156.1L170.7 273.6L161.6 280.5L155.8 288.5L153.8 297.1L155.8 305.7L161.6 313.7L170.7 320.6z" fill="#f3d48c" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M510.6 483.9L518.3 487.4L527.3 489.5L537 490.3L546.7 489.5L555.7 487.4L563.5 483.9L738.5 382.9L744.4 378.4L748.2 373.2L749.5 367.6L748.2 362L744.4 356.8L738.5 352.3L441.4 180.8L433.6 177.3L424.6 175.2L414.9 174.4L405.2 175.2L396.2 177.3L388.5 180.8L213.4 281.8L207.5 286.3L203.8 291.5L202.5 297.1L203.8 302.7L207.5 307.9L213.4 312.4z" fill="#f7dfa8" stroke="#b9a05e" stroke-width="1" stroke-linejoin="round" /><path d="M287.7 313L292.3 309.6L295.6 305.8L297.2 301.6L297.2 297.3L295.6 293.1L292.3 289.3L287.7 285.9L281.9 283.3L275.2 281.4L268 280.5L260.6 280.5L253.4 281.4L246.7 283.3L240.9 285.9L236.3 289.3L233.1 293.1L231.4 297.3L231.4 301.6L233.1 305.8L236.3 309.6L240.9 313L246.7 315.6L253.4 317.5L260.6 318.4L268 318.4L275.2 317.5L281.9 315.6z" fill="#f3d48c" stroke="#a1863d" stroke-width="1" stroke-linejoin="round" /><path d="M270.4 303L272.7 300.7L272.7 298.2L270.4 295.9L266.6 294.6L262.1 294.6L258.2 295.9L256 298.2L256 300.7L258.2 303L262.1 304.3L266.6 304.3z" fill="#5a636c" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M556.4 468.1L561 464.7L564.2 460.9L565.8 456.7L565.8 452.4L564.2 448.2L561 444.4L556.4 441L550.6 438.4L543.9 436.5L536.7 435.6L529.2 435.6L522 436.5L515.3 438.4L509.5 441L504.9 444.4L501.7 448.2L500.1 452.4L500.1 456.7L501.7 460.9L504.9 464.7L509.5 468.1L515.3 470.7L522 472.6L529.2 473.5L536.7 473.5L543.9 472.6L550.6 470.7z" fill="#f3d48c" stroke="#a1863d" stroke-width="1" stroke-linejoin="round" /><path d="M539.1 458.1L541.3 455.8L541.3 453.3L539.1 451L535.2 449.7L530.7 449.7L526.8 451L524.6 453.3L524.6 455.8L526.8 458.1L530.7 459.4L535.2 459.4z" fill="#5a636c" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M442.4 223.7L447 220.3L450.2 216.5L451.9 212.3L451.9 208L450.2 203.8L447 200L442.4 196.6L436.6 194L429.9 192.1L422.7 191.2L415.3 191.2L408.1 192.1L401.4 194L395.6 196.6L391 200L387.7 203.8L386.1 208L386.1 212.3L387.7 216.5L391 220.3L395.6 223.7L401.4 226.3L408.1 228.2L415.3 229.1L422.7 229.1L429.9 228.2L436.6 226.3z" fill="#f3d48c" stroke="#a1863d" stroke-width="1" stroke-linejoin="round" /><path d="M425.1 213.7L427.3 211.4L427.3 208.9L425.1 206.6L421.2 205.3L416.7 205.3L412.9 206.6L410.6 208.9L410.6 211.4L412.9 213.7L416.7 215L421.2 215z" fill="#5a636c" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M711 378.8L715.6 375.4L718.9 371.6L720.5 367.4L720.5 363.1L718.9 358.9L715.6 355.1L711 351.7L705.2 349.1L698.5 347.2L691.3 346.3L683.9 346.3L676.7 347.2L670 349.1L664.2 351.7L659.6 355.1L656.4 358.9L654.7 363.1L654.7 367.4L656.4 371.6L659.6 375.4L664.2 378.8L670 381.4L676.7 383.3L683.9 384.2L691.3 384.2L698.5 383.3L705.2 381.4z" fill="#f3d48c" stroke="#a1863d" stroke-width="1" stroke-linejoin="round" /><path d="M693.7 368.8L696 366.5L696 364L693.7 361.7L689.9 360.4L685.4 360.4L681.5 361.7L679.3 364L679.3 366.5L681.5 368.8L685.4 370.1L689.9 370.1z" fill="#5a636c" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M581.8 393.5L585.8 390.5L588.6 387.2L590 383.6L590 379.8L588.6 376.2L585.8 372.9L581.8 370L576.8 367.6L570.9 366L564.7 365.2L558.2 365.2L551.9 366L546.1 367.6L541.1 370L537.1 372.9L534.3 376.2L532.8 379.8L532.8 383.6L534.3 387.2L537.1 390.5L541.1 393.5L546.1 395.8L551.9 397.4L558.2 398.2L564.7 398.2L570.9 397.4L576.8 395.8z" fill="#5a636c" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M138.1 466.3L423.1 630.8L423.1 536.8L138.1 372.3z" fill="#9aa2aa" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M423.1 630.8L475.6 600.5L475.6 506.5L423.1 536.8z" fill="#868f98" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M138.1 372.3L423.1 536.8L475.6 506.5L190.6 342z" fill="#b5bcc3" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M190.6 342L475.6 506.5L465.8 512.1L180.9 347.6z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" /><circle cx="130" cy="297.1" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><circle cx="272.5" cy="214.8" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><circle cx="414.9" cy="132.6" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><circle cx="333.5" cy="414.6" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><circle cx="618.4" cy="250.1" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><circle cx="537" cy="532.1" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><circle cx="679.5" cy="449.9" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><circle cx="821.9" cy="367.6" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="1.8"/><path d="M476 332.4L476 282.4" stroke="#1f6fd0" stroke-width="3"/><path d="M476 282.4L471.6 291.4L480.3 291.4z" fill="#1f6fd0"/><path d="M476 332.4L516 309.4" stroke="#2b8a3e" stroke-width="3"/><path d="M516 309.4L506 310.1L510.3 317.6z" fill="#2b8a3e"/><path d="M476 332.4L516 355.4" stroke="#d02f2f" stroke-width="3"/><path d="M516 355.4L510.3 347.1L506 354.6z" fill="#d02f2f"/><circle cx="476" cy="332.4" r="5" fill="#fff" stroke="#222" stroke-width="2"/><text x="465" y="288.4" fill="#1f6fd0" font-weight="700" text-anchor="middle">Z</text><text x="523" y="307.4" fill="#2b8a3e" font-weight="700" text-anchor="middle">Y</text><text x="523" y="363.4" fill="#d02f2f" font-weight="700" text-anchor="middle">X</text><rect x="414" y="325.4" width="44" height="22" rx="3" fill="#fff" stroke="none"/><text x="436" y="340.9" text-anchor="middle" fill="#222" font-weight="700">Zero</text></svg>
\ No newline at end of file
```
