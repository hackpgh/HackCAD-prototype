---
id: SCR-CAM-01.CR-1
target: SCR-CAM-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 37d05f16e281
to: cf80533eec7c
---

## Clauses

@ E1 edit
~ CAM toolbar | fixed | Job setup, Add setup, Face, Pocket, Contour, Drill, Bore, Engrave, V-carve, Relief, Simulate, Post G-code, Setup [-sheet;-]{+sheet, and Import copper layers in an Electronics project;+} tools that need a job are unavailable until one exists, with the reason on hover

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,56 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/cam"
+@Screen(title: "router-table-top — HackCAD", id: "SCR-CAM-01", device: .wide)
+
+AppWindow(tab: "CAM", type: "Woodworking", selected: "Pocket · T-track slots selected", hint: "Each operation came from a model feature · click one to review it") tools: {
+  HBoxLayout(spacing: 4) { CamTools() }.id("E1").ref("F-CAM-2.AC1")
+  Callout(1)
+} left: {
+  HBoxLayout(spacing: 6) { Label("Job").bold(); Callout(2) }
+  HBoxLayout(spacing: 4) { Text("Shapeoko 3 XL · 21 × 15 in ·"); Text("✓ fits").foregroundStyle(.green).bold() }.padding(.horizontal, 6).padding(.bottom, 4).id("E2").ref("F-CAM-1.AC1")
+  HBoxLayout(spacing: 6) { Label("Setups").bold(); Callout(3); Spacer(); Label("State"); Callout(4) }
+  VStack(alignment: .leading, spacing: 0) {
+    SetupRow(name: "Setup A · top")
+    OpRow(name: "1 Drill · pin holes", bit: "T3 · 1/8 in flat")
+    OpRow(name: "2 Pocket · T-track slots", bit: "T1 · 1/4 in flat upcut", selected: true)
+    OpRow(name: "3 Contour · bit opening", bit: "T1 · 1/4 in flat upcut")
+    OpRow(name: "4 Drill · screw holes", bit: "T3 · 1/8 in flat")
+    VStack(spacing: 0) { OpRow(name: "5 Countersink · screws", bit: "T4 · 82° countersink", state: "Needs a bit") }.id("E4")
+    OpRow(name: "6 Engrave · fence scale", bit: "T2 · 60° V-bit", state: "Calculating")
+    SetupRow(name: "Setup B · flip on X")
+    OpRow(name: "7 Pocket · recess", bit: "T1 · 1/4 in flat upcut")
+    OpRow(name: "8 Contour · outline, tabs", bit: "T1 · 1/4 in flat upcut")
+    Spacer()
+  }
+  .frame(maxWidth: .infinity, maxHeight: .infinity).background(.surface).border(.separator).id("E3").ref("F-CAM-1.AC4")
+} viewport: {
+  ZStack(alignment: .bottomLeading) {
+    ZStack { ZStack { ZStack { Viewport(picture: "SCR-CAM-01/viewport.svg", cube: "shared/cube-iso.svg") }.id("E5") }.id("E6") }.id("E7")
+    VStack(alignment: .leading, spacing: 6) {
+      VStack(alignment: .leading, spacing: 8) {
+        Text("Export side as DXF")
+        Text("Export side as SVG")
+      }
+      .padding(8).frame(width: 136).background(.surface).border(.separator).id("E8").ref("F-CAM-1.AC6")
+      Callout(8)
+    }
+    .padding(.bottom, 242)
+  }
+} right: {
+  Label("Properties")
+  VBoxLayout(spacing: 10) {
+    Text("Pocket · T-track slots").bold()
+    FormLayout {
+      FormRow("Depth:") { LineEdit("3/8 in") }
+    }
+    BitCard(picture: "SCR-CAM-06/bit-flat.svg", name: "1/4 in flat upcut", note: "drawer B3")
+    HBoxLayout(spacing: 6) { PushButton("Use this tool", default: true); PushButton("Choose another") }
+    Feeds(feed: "60 in/min", plunge: "20 in/min", chip: "0.0017 in")
+    Spacer()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Stock: 3/4 in MDF"); Step(label: "Table top"); Step(label: "Pocket: slots"); Step(label: "Bit opening"); Step(label: "Screw holes"); Step(label: "Fence scale"); Step(label: "Pocket: recess")
+  RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M481.3 534L765 370.2L765 352.6L481.3 516.5z" fill="#b3a482" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M76 282.4L481.3 516.5L765 352.6L359.7 118.7z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M76 300L481.3 534L481.3 516.5L438.2 491.6L438.2 500.4L423 491.6L423 482.8L134.3 316.1L134.3 324.9L119.1 316.1L119.1 307.3L76 282.4z" fill="#c3b597" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><clipPath id="s0"><path d="M119.1 307.3L119.1 316.1L134.3 324.9L134.3 316.1L418 152.3L402.8 143.5z"/></clipPath><path d="M119.1 307.3L119.1 316.1L134.3 324.9L134.3 316.1L418 152.3L402.8 143.5z" fill="#8f8162" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><g clip-path="url(#s0)"><path d="M119.1 316.1L134.3 324.9L418 161.1L402.8 152.3z" fill="#c0b190" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /></g><path d="M119.1 307.3L119.1 316.1L134.3 324.9L134.3 316.1L418 152.3L402.8 143.5z" fill="none" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><clipPath id="s1"><path d="M423 482.8L423 491.6L438.2 500.4L438.2 491.6L721.9 327.8L706.7 319z"/></clipPath><path d="M423 482.8L423 491.6L438.2 500.4L438.2 491.6L721.9 327.8L706.7 319z" fill="#8f8162" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><g clip-path="url(#s1)"><path d="M423 491.6L438.2 500.4L721.9 336.6L706.7 327.8z" fill="#c0b190" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /></g><path d="M423 482.8L423 491.6L438.2 500.4L438.2 491.6L721.9 327.8L706.7 319z" fill="none" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><path d="M415.4 338L418.4 335.9L420.5 333.3L421.6 330.6L421.6 327.9L420.5 325.2L418.4 322.6L415.4 320.5L411.7 318.7L407.3 317.5L402.6 316.9L397.8 316.9L393.1 317.5L388.8 318.7L385 320.5L382 322.6L379.9 325.2L378.9 327.9L378.9 330.6L379.9 333.3L382 335.9L385 338L388.8 339.8L393.1 341L397.8 341.6L402.6 341.6L407.3 341L411.7 339.8z" fill="#3d4650" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><path d="M485.1 332.8L487 331.1L487.6 329.2L487 327.4L485.1 325.7L482.3 324.7L479 324.3L475.8 324.7L473 325.7L471.1 327.4L470.4 329.2L471.1 331.1L473 332.8L475.8 333.8L479 334.2L482.3 333.8z" fill="#a39470" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M481.7 330.8L482.7 329.6L482.4 328.3L480.7 327.3L478.5 327.1L476.4 327.7L475.4 328.9L475.7 330.2L477.3 331.2L479.6 331.4z" fill="#3d4650" stroke="#6b7278" stroke-width="0.6" stroke-linejoin="round" /><path d="M406.3 287.3L408.2 285.6L408.8 283.7L408.2 281.8L406.3 280.2L403.5 279.2L400.2 278.8L396.9 279.2L394.2 280.2L392.3 281.8L391.6 283.7L392.3 285.6L394.2 287.3L396.9 288.3L400.2 288.7L403.5 288.3z" fill="#a39470" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M402.9 285.3L403.9 284.1L403.5 282.8L401.9 281.8L399.6 281.6L397.6 282.2L396.6 283.4L396.9 284.7L398.5 285.7L400.8 285.9z" fill="#3d4650" stroke="#6b7278" stroke-width="0.6" stroke-linejoin="round" /><path d="M327.5 332.8L329.4 331.1L330 329.2L329.4 327.4L327.5 325.7L324.7 324.7L321.4 324.3L318.1 324.7L315.3 325.7L313.5 327.4L312.8 329.2L313.5 331.1L315.3 332.8L318.1 333.8L321.4 334.2L324.7 333.8z" fill="#a39470" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M324.1 330.8L325.1 329.6L324.7 328.3L323.1 327.3L320.8 327.1L318.8 327.7L317.7 328.9L318.1 330.2L319.7 331.2L322 331.4z" fill="#3d4650" stroke="#6b7278" stroke-width="0.6" stroke-linejoin="round" /><path d="M406.3 378.3L408.2 376.7L408.8 374.8L408.2 372.9L406.3 371.2L403.5 370.2L400.2 369.8L396.9 370.2L394.2 371.2L392.3 372.9L391.6 374.8L392.3 376.7L394.2 378.3L396.9 379.3L400.2 379.7L403.5 379.3z" fill="#a39470" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M402.9 376.3L403.9 375.1L403.5 373.8L401.9 372.8L399.6 372.6L397.6 373.2L396.6 374.4L396.9 375.7L398.5 376.7L400.8 376.9z" fill="#3d4650" stroke="#6b7278" stroke-width="0.6" stroke-linejoin="round" /><path d="M290.8 266.1L309 276.6M295.9 263.1L303 267.2M300.9 260.2L312.1 266.7M306 257.3L313.1 261.4M311.1 254.4L329.3 264.9M316.1 251.4L323.2 255.5M321.2 248.5L332.3 255M326.3 245.6L333.4 249.7M331.3 242.7L349.6 253.2M336.4 239.7L343.5 243.8M341.5 236.8L352.6 243.3M346.5 233.9L353.6 238M351.6 231L369.8 241.5M356.7 228L363.8 232.1M361.7 225.1L372.9 231.6M366.8 222.2L373.9 226.3M371.9 219.3L390.1 229.8M376.9 216.3L384 220.4M382 213.4L393.1 219.9M387.1 210.5L394.2 214.6M392.1 207.6L410.4 218.1M397.2 204.6L404.3 208.7M402.3 201.7L413.4 208.2M407.3 198.8L414.4 202.9M412.4 195.9L430.6 206.4M417.5 192.9L424.5 197M422.5 190L433.7 196.5M427.6 187.1L434.7 191.2M432.7 184.2L450.9 194.7M437.7 181.2L444.8 185.3M442.8 178.3L453.9 184.8M290.8 266.1L442.8 178.3M509.7 392.4L491.4 381.9M514.7 389.5L507.6 385.4M519.8 386.6L508.6 380.1M524.9 383.7L517.8 379.6M529.9 380.7L511.7 370.2M535 377.8L527.9 373.7M540.1 374.9L528.9 368.4M545.1 372L538 367.9M550.2 369L531.9 358.5M555.3 366.1L548.2 362M560.3 363.2L549.2 356.7M565.4 360.3L558.3 356.2M570.5 357.3L552.2 346.8M575.5 354.4L568.4 350.3M580.6 351.5L569.4 345M585.6 348.6L578.6 344.5M590.7 345.6L572.5 335.1M595.8 342.7L588.7 338.6M600.8 339.8L589.7 333.3M605.9 336.9L598.8 332.8M611 333.9L592.7 323.4M616 331L609 326.9M621.1 328.1L610 321.6M626.2 325.2L619.1 321.1M631.2 322.2L613 311.7M636.3 319.3L629.2 315.2M641.4 316.4L630.2 309.9M646.4 313.5L639.4 309.4M651.5 310.5L633.3 300M656.6 307.6L649.5 303.5M661.6 304.7L650.5 298.2M509.7 392.4L661.6 304.7" stroke="#5d523c" stroke-width="1" fill="none"/><path d="M55.7 300L481.3 545.7L481.3 528.2L55.7 282.4z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.2" stroke-linejoin="round" fill-opacity=".22" stroke-dasharray="6 4"/><path d="M481.3 545.7L785.3 370.2L785.3 352.6L481.3 528.2z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.2" stroke-linejoin="round" fill-opacity=".28" stroke-dasharray="6 4"/><path d="M55.7 282.4L481.3 528.2L785.3 352.6L359.7 107z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.2" stroke-linejoin="round" fill-opacity=".06" stroke-dasharray="6 4"/><path d="M412.8 336.5L415.6 334.4L417.4 331.9L418 329.2L417.4 326.6L415.6 324.1L412.8 322L409.1 320.4L404.8 319.3L400.2 319L395.6 319.3L391.3 320.4L387.7 322L384.8 324.1L383.1 326.6L382.5 329.2L383.1 331.9L384.8 334.4L387.7 336.5L391.3 338.1L395.6 339.2L400.2 339.5L404.8 339.2L409.1 338.1" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" opacity="0.35"/><path d="M483.1 331.6L484.7 329.8L484.1 327.7L481.6 326.3L478.1 326L475 326.9L473.4 328.7L473.9 330.8L476.4 332.2L479.9 332.5" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" opacity="0.35"/><path d="M404.3 286.1L405.9 284.3L405.3 282.2L402.8 280.8L399.3 280.5L396.2 281.4L394.6 283.2L395.1 285.3L397.6 286.7L401.1 287" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" opacity="0.35"/><path d="M325.5 331.6L327.1 329.8L326.5 327.7L324 326.3L320.5 326L317.4 326.9L315.8 328.7L316.3 330.8L318.8 332.2L322.3 332.5" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" opacity="0.35"/><path d="M404.3 377.1L405.9 375.3L405.3 373.2L402.8 371.8L399.3 371.5L396.2 372.4L394.6 374.2L395.1 376.3L397.6 377.7L401.1 378" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" opacity="0.35"/><path d="M69.9 282.4L481.3 520L771.1 352.6L359.7 115.1L69.9 282.4" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" opacity="0.35"/><path d="M114.1 313.8L414 140.6L418.5 143.2L118.6 316.4L123 319L422.9 145.8" fill="none" stroke="#1f6fd0" stroke-width="1.7" stroke-linejoin="round"/><path d="M418.1 489.3L718 316.1L722.4 318.7L422.5 491.9L427 494.5L726.9 321.3" fill="none" stroke="#1f6fd0" stroke-width="1.7" stroke-linejoin="round"/><path d="M422.9 145.8L422.9 111.9L418.1 455.4L418.1 489.3" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-linejoin="round" stroke-dasharray="1 5" stroke-linecap="round"/><path d="M55.7 282.4L55.7 236.4" stroke="#1f6fd0" stroke-width="3"/><path d="M55.7 236.4L51.4 245.5L60.1 245.5z" fill="#1f6fd0"/><path d="M55.7 282.4L92.5 261.3" stroke="#2b8a3e" stroke-width="3"/><path d="M92.5 261.3L82.6 262L86.9 269.5z" fill="#2b8a3e"/><path d="M55.7 282.4L92.5 303.6" stroke="#d02f2f" stroke-width="3"/><path d="M92.5 303.6L86.9 295.4L82.6 302.9z" fill="#d02f2f"/><circle cx="55.7" cy="282.4" r="5" fill="#fff" stroke="#222" stroke-width="2"/><text x="44.7" y="242.4" fill="#1f6fd0" font-weight="700" text-anchor="middle">Z</text><text x="99.5" y="259.3" fill="#2b8a3e" font-weight="700" text-anchor="middle">Y</text><text x="99.5" y="311.6" fill="#d02f2f" font-weight="700" text-anchor="middle">X</text><rect x="33.7" y="199.4" width="44" height="22" rx="3" fill="#fff" stroke="none"/><text x="55.7" y="214.9" text-anchor="middle" fill="#222" font-weight="700">Zero</text><g><circle cx="55.7" cy="180.4" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="55.7" y="185" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">5</text></g><path d="M605 452.1L633 520.1" stroke="#6b7278"/><rect x="560" y="519.1" width="118" height="22" rx="3" fill="#fff" stroke="#9aa1a8"/><text x="619" y="534.6" text-anchor="middle" fill="#222">21 × 15 × 3/4 in</text><g><circle cx="699" cy="530.1" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="699" y="534.7" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">6</text></g><path d="M187.5 276.6L250 150" stroke="none"/><g><circle cx="448.5" cy="121.2" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="448.5" y="125.8" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">7</text></g></svg>
\ No newline at end of file
```
