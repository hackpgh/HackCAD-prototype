---
id: SCR-MACH-05.CR-1
target: SCR-MACH-05
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: f20331860b94
to: 4949debb1627
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/amber.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 26 16" width="26" height="16" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="26" height="16" fill="#f7f8fa"/><defs><pattern id="am" width="7" height="7" patternUnits="userSpaceOnUse" patternTransform="rotate(0)"><rect width="7" height="7" fill="#ffe0a3"/><path d="M0 0V7" stroke="#b36b00" stroke-width="1.6"/></pattern></defs><rect x="0.5" y="0.5" width="25" height="15" fill="url(#am)" stroke="#6b7278" stroke-width="1" /></svg>
\ No newline at end of file
--- /dev/null
+++ b/green.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 26 16" width="26" height="16" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="26" height="16" fill="#f7f8fa"/><defs><pattern id="gr" width="9" height="9" patternUnits="userSpaceOnUse" patternTransform="rotate(-45)"><rect width="9" height="9" fill="#c3e8cb"/><path d="M0 0V9" stroke="#2f8a45" stroke-width="1.3"/></pattern></defs><rect x="0.5" y="0.5" width="25" height="15" fill="url(#gr)" stroke="#6b7278" stroke-width="1" /></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,69 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/output"
+@Screen(title: "cast side plate — HackCAD", id: "SCR-MACH-05", device: .wide)
+
+AppWindow(type: "Machining", units: "mm · 0.01", selected: "Side plate pattern", hint: "Hover a colour to see what it does to the sand") tools: {
+  ToolButton("Make pattern"); ToolButton("Draft check", checked: true); ToolButton("Machining allowance"); ToolButton("Shrink"); ToolButton("Core check")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") { TreeWidget { TreeWidgetItem("Side plate") { ProcessChip(process: "cast") }; TreeWidgetItem("Side plate pattern") { ProcessChip(process: "print", on: true) }.selected() } }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Metal stock"); ListWidgetItem("Hardware"); ListWidgetItem("Bearings") }
+} viewport: {
+  ZStack(alignment: .topLeading) {
+    Viewport(picture: "SCR-MACH-05/viewport.svg", cube: "shared/cube-iso.svg")
+    HStack(spacing: 8) { Choice(items: ["Finished", "Pattern", "As-cast"], now: "Pattern").id("E1"); Callout(1) }.padding(14)
+    Region(w: 272, h: 158).id("E4").padding(.leading, 618).padding(.top, 424)
+  }
+} right: {
+  StepCard(title: "Casting", done: ["1 Make pattern"], now: "2 Draft check", next: ["3 Machining allowance", "4 Shrink", "5 Core check"])
+  HStack(spacing: 8) { Callout(2); Head(title: "Make pattern") }
+  FormLayout {
+    FormRow("Metal:") { ComboBox(items: ["A356 aluminium"], currentText: "A356 aluminium") }
+    FormRow("Mould:") { ComboBox(items: ["Green sand"], currentText: "Green sand") }
+    FormRow("Parting face:") { LineEdit("Inner face") }
+  }
+  .id("E2")
+  Separator()
+  HStack(spacing: 8) { Callout(3); Head(title: "Draft check") }
+  VStack(alignment: .leading, spacing: 4) {
+    HStack(spacing: 7) { Image("SCR-MACH-05/green.svg").frame(width: 26, height: 16); Text("✓ Comes out cleanly") }
+    HStack(spacing: 7) { Image("SCR-MACH-05/amber.svg").frame(width: 26, height: 16); Text("Might drag") }
+    HStack(spacing: 7) { Image("SCR-MACH-05/red.svg").frame(width: 26, height: 16); Text("⚠ Will tear the sand") }
+    HStack(spacing: 6) { PushButton("Add draft to red faces", default: true); LineEdit("2°").frame(width: 46) }
+  }
+  .id("E3")
+  Separator()
+  HStack(spacing: 8) { Callout(5); Head(title: "Machining allowance") }
+  VStack(alignment: .leading, spacing: 4) {
+    Text("Inner face, 4 wheel bosses, Bearing bore").foregroundStyle(.secondary)
+    HStack(spacing: 6) { Text("Allowance"); LineEdit("2 mm").frame(width: 60); Spacer(); Text("Small holes:") }.frame(width: 262)
+    ComboBox(items: ["Cast solid, drill later (under Ø12)"], currentText: "Cast solid, drill later (under Ø12)").frame(width: 262)
+  }
+  .id("E5")
+  Separator()
+  HStack(spacing: 8) { Callout(6); Head(title: "Shrink") }
+  VStack(alignment: .leading, spacing: 4) {
+    ComboBox(items: ["A356: 1.3 %"], currentText: "A356: 1.3 %").frame(width: 262)
+    HStack(spacing: 6) { Text("Source: metal list").font(.caption).foregroundStyle(.secondary); Spacer(); PushButton("Use our measured value") }.frame(width: 262)
+  }
+  .id("E6")
+  Separator()
+  HStack(spacing: 8) { Callout(7); Head(title: "Core check") }
+  VStack(alignment: .leading, spacing: 4) {
+    Text("M5 hole, top edge")
+    HStack(spacing: 10) { RadioButton("Drill after casting", checked: true); RadioButton("Sand core") }
+    Text("A core is extra work; a small hole is quicker to drill").font(.caption).foregroundStyle(.secondary)
+  }
+  .id("E7")
+  Spacer()
+  HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+} history: {
+  Step(label: "Plate"); Step(label: "Ribs"); Step(label: "Machined"); Step(label: "Fit"); Step(label: "Pattern"); Step(label: "Draft · preview", state: "active")
+  RollbackBar()
+}
--- /dev/null
+++ b/red.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 26 16" width="26" height="16" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="26" height="16" fill="#f7f8fa"/><defs><pattern id="r" width="8" height="8" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="8" height="8" fill="#f3a6a6"/><path d="M0 0V8M0 0H8" stroke="#b02525" stroke-width="1.8"/></pattern></defs><rect x="0.5" y="0.5" width="25" height="15" fill="url(#r)" stroke="#6b7278" stroke-width="1" /></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><defs><pattern id="r" width="8" height="8" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="8" height="8" fill="#f3a6a6"/><path d="M0 0V8M0 0H8" stroke="#b02525" stroke-width="1.8"/></pattern><pattern id="gr" width="9" height="9" patternUnits="userSpaceOnUse" patternTransform="rotate(-45)"><rect width="9" height="9" fill="#c3e8cb"/><path d="M0 0V9" stroke="#2f8a45" stroke-width="1.3"/></pattern><pattern id="am" width="7" height="7" patternUnits="userSpaceOnUse" patternTransform="rotate(0)"><rect width="7" height="7" fill="#ffe0a3"/><path d="M0 0V7" stroke="#b36b00" stroke-width="1.6"/></pattern></defs><path d="M574.3 59.1L561.2 56.5L628.7 95.5L641.9 98.1z" fill="#efdcb4" stroke="#efdcb4" stroke-width="0.8" /><path d="M561.2 56.5L545.7 61.9L613.2 100.9L628.7 95.5z" fill="#efdcb4" stroke="#efdcb4" stroke-width="0.8" /><path d="M545.7 61.9L289 210.1L356.5 249.1L613.2 100.9z" fill="#efdcb4" stroke="#efdcb4" stroke-width="0.8" /><path d="M289 210.1L273.5 222.6L341 261.6L356.5 249.1z" fill="#eedab2" stroke="#eedab2" stroke-width="0.8" /><path d="M273.5 222.6L260.3 240.4L327.9 279.4L341 261.6z" fill="#e5cfa3" stroke="#e5cfa3" stroke-width="0.8" /><path d="M260.3 240.4L251.5 260.6L319.1 299.6L327.9 279.4z" fill="#d9c08d" stroke="#d9c08d" stroke-width="0.8" /><path d="M251.5 260.6L248.5 280.3L316 319.3L319.1 299.6z" fill="#d0b57e" stroke="#d0b57e" stroke-width="0.8" /><path d="M248.5 280.3L248.5 557.2L316 596.2L316 319.3z" fill="#cfb37c" stroke="#cfb37c" stroke-width="0.8" /><path d="M248.5 557.2L251.5 573.3L319.1 612.3L316 596.2z" fill="#cfb37c" stroke="#cfb37c" stroke-width="0.8" /><path d="M251.5 573.3L260.3 583.4L327.9 622.4L319.1 612.3z" fill="#cfb37c" stroke="#cfb37c" stroke-width="0.8" /><path d="M653.7 124.3L650.7 108.2L641.9 98.1L628.7 95.5L613.2 100.9L356.5 249.1L341 261.6L327.9 279.4L319.1 299.6L316 319.3L316 596.2L319.1 612.3L327.9 622.4L341 625L356.5 619.6L613.2 471.4L628.7 458.9L641.9 441.1L650.7 420.9L653.7 401.2z" fill="#e3cb98" stroke="#6b7278" stroke-width="1.3" /><path d="M248.5 280.3L251.5 260.6L260.3 240.4L273.5 222.6L289 210.1L545.7 61.9L561.2 56.5L574.3 59.1L641.9 98.1L650.7 108.2L653.7 124.3L653.7 401.2L650.7 420.9L641.9 441.1L628.7 458.9L613.2 471.4L356.5 619.6L341 625L327.9 622.4L260.3 583.4L251.5 573.3L248.5 557.2z" fill="none" stroke="#6b7278" stroke-width="1.3" /><clipPath id="c"><path d="M641.9 131.1L639.7 119.7L633.5 112.5L624.2 110.7L613.2 114.6L356.5 262.8L345.5 271.6L336.2 284.2L330 298.5L327.8 312.5L327.8 589.4L330 600.8L336.2 608L345.5 609.8L356.5 606L613.2 457.8L624.2 448.9L633.5 436.3L639.7 422L641.9 408z"/></clipPath><path d="M653.7 124.3L650.7 108.2L641.9 98.1L628.7 95.5L613.2 100.9L356.5 249.1L341 261.6L327.9 279.4L319.1 299.6L316 319.3L316 596.2L319.1 612.3L327.9 622.4L341 625L356.5 619.6L613.2 471.4L628.7 458.9L641.9 441.1L650.7 420.9L653.7 401.2z" fill="#e3cb98" stroke="#6b7278" stroke-width="1.3" /><g clip-path="url(#c)"><path d="M641.9 131.1L639.7 119.7L633.5 112.5L624.2 110.7L613.2 114.6L356.5 262.8L345.5 271.6L336.2 284.2L330 298.5L327.8 312.5L327.8 589.4L330 600.8L336.2 608L345.5 609.8L356.5 606L613.2 457.8L624.2 448.9L633.5 436.3L639.7 422L641.9 408z" fill="url(#r)" stroke="none" stroke-width="1.3" /><path d="M601.4 107.7L599.2 96.3L593 89.1L583.7 87.3L572.7 91.1L316 239.4L305 248.2L295.7 260.8L289.5 275.1L287.3 289.1L287.3 566L289.5 577.4L295.7 584.6L305 586.4L316 582.5L572.7 434.4L583.7 425.5L593 412.9L599.2 398.6L601.4 384.6z" fill="url(#gr)" stroke="#6b7278" stroke-width="1.3" /><path d="M319.4 331L320.3 322.8L323.1 314.1L327.5 305.7L333.2 298.2L339.7 292.3L346.4 288.4L352.8 286.8L358.5 287.8L370.3 294.6L374.7 297.9L377.5 303.4L378.5 310.5L377.5 318.8L374.7 327.5L370.3 335.9L364.7 343.3L358.2 349.3L351.5 353.1L345 354.7L339.4 353.7L327.5 346.9L323.1 343.6L320.3 338.1z" fill="url(#am)" stroke="#6b7278" stroke-width="0.8" /><path d="M378.5 310.5L377.5 303.4L374.7 297.9L370.3 294.6L364.7 293.7L358.2 295.2L351.5 299.1L345 305L339.4 312.5L335 320.9L332.2 329.6L331.2 337.8L332.2 345L335 350.4L339.4 353.7L345 354.7L351.5 353.1L358.2 349.3L364.7 343.3L370.3 335.9L374.7 327.5L377.5 318.8z" fill="url(#gr)" stroke="#6b7278" stroke-width="1.3" /><path d="M359.7 321.3L359.1 318.9L357.3 317.9L354.8 318.5L352.4 320.7L350.6 323.8L349.9 327L350.6 329.5L352.4 330.5L354.8 329.8L357.3 327.7L359.1 324.6z" fill="#39414a" stroke="#39414a" stroke-width="0.6" /><path d="M522 214L523 205.8L525.8 197.1L530.2 188.7L535.8 181.2L542.3 175.3L549 171.4L555.5 169.8L561.1 170.8L573 177.6L577.4 180.9L580.2 186.4L581.1 193.5L580.2 201.8L577.4 210.5L573 218.9L567.3 226.3L560.8 232.3L554.1 236.1L547.7 237.7L542 236.7L530.2 229.9L525.8 226.6L523 221.1z" fill="url(#am)" stroke="#6b7278" stroke-width="0.8" /><path d="M581.1 193.5L580.2 186.4L577.4 180.9L573 177.6L567.3 176.7L560.8 178.2L554.1 182.1L547.7 188L542 195.5L537.6 203.9L534.8 212.6L533.8 220.8L534.8 228L537.6 233.4L542 236.7L547.7 237.7L554.1 236.1L560.8 232.3L567.3 226.3L573 218.9L577.4 210.5L580.2 201.8z" fill="url(#gr)" stroke="#6b7278" stroke-width="1.3" /><path d="M562.4 204.3L561.7 201.9L559.9 200.9L557.5 201.5L555 203.7L553.2 206.8L552.6 210L553.2 212.5L555 213.5L557.5 212.8L559.9 210.7L561.7 207.6z" fill="#39414a" stroke="#39414a" stroke-width="0.6" /><path d="M415.6 236.4L416.8 226.4L420.2 215.9L425.5 205.7L432.4 196.6L440.3 189.4L448.4 184.7L456.3 182.8L463.1 183.9L475 190.8L480.3 194.8L483.7 201.4L484.9 210.1L483.7 220.1L480.3 230.7L475 240.9L468.1 249.9L460.2 257.1L452.1 261.8L444.2 263.7L437.4 262.6L425.5 255.8L420.2 251.7L416.8 245.1z" fill="url(#am)" stroke="#6b7278" stroke-width="0.8" /><path d="M484.9 210.1L483.7 201.4L480.3 194.8L475 190.8L468.1 189.6L460.2 191.5L452.1 196.2L444.2 203.4L437.4 212.5L432 222.7L428.6 233.2L427.5 243.2L428.6 251.9L432 258.5L437.4 262.6L444.2 263.7L452.1 261.8L460.2 257.1L468.1 249.9L475 240.9L480.3 230.7L483.7 220.1z" fill="url(#gr)" stroke="#6b7278" stroke-width="1.3" /><path d="M474.7 215.9L474 210.3L471.8 206.1L468.3 203.4L463.9 202.7L458.8 203.9L453.5 207L448.4 211.6L444 217.5L440.5 224.1L438.3 230.9L437.6 237.4L438.3 243L440.5 247.3L444 249.9L448.4 250.6L453.5 249.4L458.8 246.4L463.9 241.7L468.3 235.9L471.8 229.2L474 222.4z" fill="#39414a" stroke="#39414a" stroke-width="1" /><path d="M287.3 415.8L601.4 234.5L635.2 254L321.1 435.3z" fill="url(#r)" stroke="#6b7278" stroke-width="1.3" /><path d="M321.1 449L635.2 267.6L635.2 254L321.1 435.3z" fill="url(#gr)" stroke="#6b7278" stroke-width="1.3" /><path d="M319.4 506.5L320.3 498.3L323.1 489.6L327.5 481.2L333.2 473.7L339.7 467.8L346.4 463.9L352.8 462.3L358.5 463.3L370.3 470.1L374.7 473.4L377.5 478.9L378.5 486L377.5 494.3L374.7 503L370.3 511.4L364.7 518.8L358.2 524.8L351.5 528.6L345 530.2L339.4 529.2L327.5 522.4L323.1 519.1L320.3 513.6z" fill="url(#am)" stroke="#6b7278" stroke-width="0.8" /><path d="M378.5 486L377.5 478.9L374.7 473.4L370.3 470.1L364.7 469.2L358.2 470.7L351.5 474.6L345 480.5L339.4 488L335 496.4L332.2 505.1L331.2 513.3L332.2 520.5L335 525.9L339.4 529.2L345 530.2L351.5 528.6L358.2 524.8L364.7 518.8L370.3 511.4L374.7 503L377.5 494.3z" fill="url(#gr)" stroke="#6b7278" stroke-width="1.3" /><path d="M359.7 496.8L359.1 494.4L357.3 493.4L354.8 494L352.4 496.2L350.6 499.3L349.9 502.5L350.6 505L352.4 506L354.8 505.3L357.3 503.2L359.1 500.1z" fill="#39414a" stroke="#39414a" stroke-width="0.6" /><path d="M522 389.5L523 381.3L525.8 372.6L530.2 364.2L535.8 356.7L542.3 350.8L549 346.9L555.5 345.3L561.1 346.3L573 353.1L577.4 356.4L580.2 361.9L581.1 369L580.2 377.3L577.4 386L573 394.4L567.3 401.8L560.8 407.8L554.1 411.6L547.7 413.2L542 412.2L530.2 405.4L525.8 402.1L523 396.6z" fill="url(#am)" stroke="#6b7278" stroke-width="0.8" /><path d="M581.1 369L580.2 361.9L577.4 356.4L573 353.1L567.3 352.2L560.8 353.7L554.1 357.6L547.7 363.5L542 371L537.6 379.4L534.8 388.1L533.8 396.3L534.8 403.5L537.6 408.9L542 412.2L547.7 413.2L554.1 411.6L560.8 407.8L567.3 401.8L573 394.4L577.4 386L580.2 377.3z" fill="url(#gr)" stroke="#6b7278" stroke-width="1.3" /><path d="M562.4 379.8L561.7 377.4L559.9 376.4L557.5 377L555 379.2L553.2 382.3L552.6 385.5L553.2 388L555 389L557.5 388.3L559.9 386.2L561.7 383.1z" fill="#39414a" stroke="#39414a" stroke-width="0.6" /><path d="M427.5 403.1L427.1 400.6L426.1 398.7L424.5 397.5L422.5 397.1L420.2 397.7L417.8 399.1L415.5 401.2L413.5 403.8L411.9 406.9L410.9 410L410.6 412.9L410.9 415.4L411.9 417.4L413.5 418.6L415.5 418.9L417.8 418.4L420.2 417L422.5 414.9L424.5 412.2L426.1 409.2L427.1 406.1z" fill="#8d96a0" stroke="#6b7278" stroke-width="1" /><path d="M423.7 405.3L423.1 402.9L421.4 401.9L419 402.6L416.6 404.7L414.9 407.7L414.3 410.8L414.9 413.1L416.6 414.1L419 413.5L421.4 411.4L423.1 408.4z" fill="#39414a" stroke="#39414a" stroke-width="0.5" /><path d="M478.1 373.9L477.8 371.4L476.8 369.4L475.2 368.2L473.2 367.9L470.9 368.4L468.5 369.8L466.2 371.9L464.1 374.6L462.6 377.6L461.6 380.7L461.2 383.7L461.6 386.2L462.6 388.1L464.1 389.3L466.2 389.7L468.5 389.1L470.9 387.7L473.2 385.6L475.2 383L476.8 379.9L477.8 376.8z" fill="#8d96a0" stroke="#6b7278" stroke-width="1" /><path d="M474.4 376L473.8 373.7L472 372.7L469.7 373.3L467.3 375.4L465.6 378.4L464.9 381.5L465.6 383.9L467.3 384.9L469.7 384.2L472 382.1L473.8 379.1z" fill="#39414a" stroke="#39414a" stroke-width="0.5" /></g><path d="M641.9 131.1L639.7 119.7L633.5 112.5L624.2 110.7L613.2 114.6L356.5 262.8L345.5 271.6L336.2 284.2L330 298.5L327.8 312.5L327.8 589.4L330 600.8L336.2 608L345.5 609.8L356.5 606L613.2 457.8L624.2 448.9L633.5 436.3L639.7 422L641.9 408z" fill="none" stroke="#6b7278" stroke-width="1.3" /><path d="M628.4 101.9L746.4 169.9" stroke="#1f6fd0" stroke-width="4" fill="none" /><path d="M758.4 176.9L742.4 160.9L735.4 174.9z" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.3" /><rect x="720.4" y="132.8" width="42.1" height="22.1" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1.2" /><text x="741.4" y="148.6" text-anchor="middle" font-weight="600" fill="#1f6fd0" >Pull</text><rect x="124.7" y="107.2" width="70.7" height="25.5" rx="3" fill="#f6e8c8" stroke="#8a6a2c" stroke-width="1.2" /><text x="160" y="125.4" font-size="15" text-anchor="middle" font-weight="600" fill="#5f4715" >Pattern</text><path d="M623.3 329.1L624 464" stroke="#444" stroke-width="1.1"/><path d="M623.3 329.1L623.3 346.1L627.8 342.1L631.3 349.1L634.3 347.6L630.8 341.1L636.3 341.1z" fill="#fff" stroke="#111" stroke-width="1.2" /><rect x="618" y="424" width="272" height="158" rx="5" fill="#fff" stroke="#8d96a0" stroke-width="1.2" /><path d="M638 435L647 451.2H629z" fill="#c92a2a"/><text x="638" y="449.4" font-size="11" text-anchor="middle" font-weight="600" fill="#fff" >!</text><text x="654" y="449" font-weight="600" fill="#222" >Will tear the sand</text><rect x="634" y="506" width="112" height="64" fill="#dcc9a0" stroke="#9a8455" stroke-width="1.3" /><circle cx="642" cy="516" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="679" cy="539" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="716" cy="562" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="655" cy="535" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="692" cy="558" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="729" cy="531" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="668" cy="554" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="705" cy="527" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="644" cy="550" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="681" cy="523" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="718" cy="546" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="657" cy="519" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="694" cy="542" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="731" cy="565" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="670" cy="538" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="707" cy="561" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="646" cy="534" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="683" cy="557" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="720" cy="530" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="659" cy="553" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="696" cy="526" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="733" cy="549" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="672" cy="522" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="709" cy="545" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="648" cy="518" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="685" cy="541" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><rect x="668" y="506" width="44" height="36" fill="#e3cb98" stroke="#7a6232" stroke-width="1.3" /><rect x="762" y="506" width="112" height="64" fill="#dcc9a0" stroke="#9a8455" stroke-width="1.3" /><circle cx="770" cy="516" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="807" cy="539" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="844" cy="562" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="783" cy="535" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="820" cy="558" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="857" cy="531" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="796" cy="554" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="833" cy="527" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="772" cy="550" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="809" cy="523" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="846" cy="546" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="785" cy="519" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="822" cy="542" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="859" cy="565" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="798" cy="538" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="835" cy="561" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="774" cy="534" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="811" cy="557" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="848" cy="530" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="787" cy="553" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="824" cy="526" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="861" cy="549" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="800" cy="522" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="837" cy="545" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="776" cy="518" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><circle cx="813" cy="541" r="0.9" fill="#9a8455" stroke="none" stroke-width="1.3" /><path d="M793 506L791 518L798 526L795 542L841 542L845 530L839 520L844 506z" fill="#fff" stroke="#c92a2a" stroke-width="1.8" /><rect x="796" y="468" width="44" height="36" fill="#e3cb98" stroke="#7a6232" stroke-width="1.3" /><path d="M856 500L856 474" stroke="#1f6fd0" stroke-width="2.5" fill="none" /><path d="M856 466L851 476L861 476z" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.3" /><circle cx="792" cy="512" r="2" fill="#dcc9a0" stroke="#9a8455" stroke-width="0.8" /><circle cx="844" cy="507" r="2" fill="#dcc9a0" stroke="#9a8455" stroke-width="0.8" /><circle cx="792" cy="502" r="2" fill="#dcc9a0" stroke="#9a8455" stroke-width="0.8" /><circle cx="844" cy="497" r="2" fill="#dcc9a0" stroke="#9a8455" stroke-width="0.8" /><g><circle cx="870" cy="444" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="870" y="449" font-size="13" text-anchor="middle" fill="#fff" font-weight="700">4</text></g></svg>
\ No newline at end of file
```
