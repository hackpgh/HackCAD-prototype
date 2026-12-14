---
id: DLG-ASM-01.CR-1
target: DLG-ASM-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 80b3110af56d
to: 495461820182
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/ball.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 44 32" width="44" height="32" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect x="0.7" y="0.7" width="42.6" height="30.6" rx="3" fill="#f7f8fa" stroke="#b9c0c7" stroke-width="1"/><path d="M12 28L15 18L29 18L32 28z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.1"/><circle cx="22" cy="15" r="6" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M22 9L22 4" fill="none" stroke="#6b7278" stroke-width="3"/><path d="M27.2 5.9L28.7 7L30 8.3L31.1 9.8L31.9 11.4L32.3 13.2L32.5 15L32.3 16.8" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M32.5 15L31.9 18.6" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M31.5 20.6L35 16.3L29.8 15.3z" fill="#1f6fd0"/><path d="M16.8 24.1L15.3 23L14 21.7L12.9 20.2L12.1 18.6L11.7 16.8L11.5 15L11.7 13.2" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M11.5 15L12.1 11.4" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M12.5 9.4L9 13.7L14.2 14.7z" fill="#1f6fd0"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/cylindrical.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 44 32" width="44" height="32" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect x="0.7" y="0.7" width="42.6" height="30.6" rx="3" fill="#f7f8fa" stroke="#b9c0c7" stroke-width="1"/><rect x="15" y="9" width="12" height="14" rx="0" fill="#d4d9de" stroke="#6b7278" stroke-width="1.1"/><rect x="5" y="13" width="30" height="6" rx="0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.1"/><path d="M8 27L30 27" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M32 27L27.2 24.4L27.2 29.6z" fill="#1f6fd0"/><path d="M6 27L10.8 29.6L10.8 24.4z" fill="#1f6fd0"/><path d="M35.1 11.1L36 11L36.9 11.1L37.7 11.3L38.5 11.7L39.2 12.2L39.8 12.8L40.3 13.5L40.7 14.3L40.9 15.1L41 16L40.9 16.9L40.7 17.7L40.3 18.5L39.8 19.2L39.2 19.8L38.5 20.3L37.7 20.7L36.9 20.9" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M37.7 20.7L36 21" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M34 21.3L39.2 23.1L38.3 17.9z" fill="#1f6fd0"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/fixed.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 44 32" width="44" height="32" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect x="0.7" y="0.7" width="42.6" height="30.6" rx="3" fill="#f7f8fa" stroke="#b9c0c7" stroke-width="1"/><rect x="8" y="18" width="28" height="7" rx="0" fill="#d4d9de" stroke="#6b7278" stroke-width="1.1"/><rect x="15" y="8" width="14" height="10" rx="0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.1"/><circle cx="19" cy="13" r="1.6" fill="#444" stroke="none" stroke-width="1.3"/><circle cx="25" cy="13" r="1.6" fill="#444" stroke="none" stroke-width="1.3"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,76 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/motion"
+@Screen(title: "camera slider — HackCAD", id: "DLG-ASM-01", device: .fit, chrome: "none")
+
+VStack(alignment: .leading, spacing: 14) {
+  Titled(title: "camera slider") {
+    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Carriage", hint: "Enter adds the joint. Escape removes the preview") tools: {
+      AssemblyTools(on: "Joint")
+    } left: {
+      Label("Assembly tree")
+      TreeWidget {
+        TreeWidgetItem("Rail") { ProcessChip(process: "cut") }
+        TreeWidgetItem("End plate × 2") { ProcessChip(process: "print") }
+        TreeWidgetItem("Carriage") { ProcessChip(process: "print", on: true) }.selected()
+        TreeWidgetItem("V-wheel kit × 4") { ProcessChip(process: "bought") }
+        TreeWidgetItem("NEMA 17") { ProcessChip(process: "bought") }
+      }
+      .frame(maxHeight: .infinity)
+      Label("Joints")
+      VStack(alignment: .leading, spacing: 2) {
+        JointRow(mark: "fixed", name: "End plate to Rail", detail: "Fixed", auto: true)
+        JointRow(mark: "fixed", name: "NEMA 17 to End plate", detail: "Fixed")
+        JointRow(mark: "revolute", name: "V-wheel kit to Carriage", detail: "Revolute · No limit")
+      }
+      .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
+    } viewport: {
+      Viewport(picture: "DLG-ASM-01/viewport.svg", cube: "shared/cube-iso.svg")
+    } right: {
+      VBoxLayout(alignment: .leading, spacing: 9) {
+        HStack(spacing: 8) { Text("Joint").bold(); Spacer(); Text("Type"); Callout(1) }
+        VStack(spacing: 1) {
+          TypeRow(mark: "fixed", name: "Fixed", line: "holds the part still")
+          TypeRow(mark: "slider", name: "Slider", line: "moves along one line, like a drawer", on: true)
+          TypeRow(mark: "revolute", name: "Revolute", line: "turns around one axis, like a hinge")
+          TypeRow(mark: "cylindrical", name: "Cylindrical", line: "slides and turns on one axis")
+          TypeRow(mark: "planar", name: "Planar", line: "moves across a flat face")
+          TypeRow(mark: "ball", name: "Ball", line: "turns any way about a point")
+        }
+        .padding(3).background(.surface).border(.separator).id("E1")
+        HStack(spacing: 6) { Label("Moving part").frame(width: 74); LineEdit("Carriage").frame(maxWidth: .infinity).id("E2"); Callout(2) }
+        HStack(spacing: 6) { Label("Moves on").frame(width: 74); LineEdit("Rail · top edge").frame(maxWidth: .infinity).id("E3"); Callout(3) }
+        HStack(spacing: 8) { Text("Limits"); Callout(4) }
+        VStack(spacing: 6) {
+          HStack(spacing: 6) { Label("Lowest").frame(width: 74); LineEdit("0 mm").frame(width: 100); Spacer() }
+          HStack(spacing: 6) { Label("Highest").frame(width: 74); LineEdit("=travel").state(.focused).frame(width: 100); Text("500 mm").foregroundStyle(.secondary); Spacer() }
+        }
+        .frame(width: 256)
+        .id("E4")
+        Spacer()
+        PanelEnd()
+      }
+      .padding(6).frame(maxHeight: .infinity)
+    } history: {
+      Step(label: "Rail"); Step(label: "End plates"); Step(label: "Carriage"); Step(label: "V-wheels"); Step(label: "Slider · preview", state: "active"); RollbackBar()
+    }
+  }
+  HStack(alignment: .top, spacing: 16) {
+    OtherState(when: "Several parts selected: the second and third drawer", width: 380) {
+      HStack(spacing: 8) { Label("Moving part").frame(width: 74); LineEdit("Drawer 2, Drawer 3").frame(maxWidth: .infinity) }
+      HStack(spacing: 8) { Label("Highest").frame(width: 74); LineEdit("=slide.travel").frame(maxWidth: .infinity); Text("22 in").foregroundStyle(.secondary) }
+      HStack(spacing: 8) { PushButton("Same as first").id("E5"); Callout(5); Spacer() }
+    }
+    OtherState(when: "The joint contradicts another", width: 460) {
+     HStack(spacing: 8) {
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) { Text("⚠").font(.title3).foregroundStyle(.red); Text("This slider and Fixed: Carriage to Rail contradict each other").bold() }
+        HStack(spacing: 8) { PushButton("Remove this joint"); PushButton("Change Fixed") }
+      }
+      .padding(8).border(.red, width: 2).cornerRadius(4).id("E6")
+      Callout(6)
+     }
+    }
+  }
+}
+.padding(4)
--- /dev/null
+++ b/planar.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 44 32" width="44" height="32" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect x="0.7" y="0.7" width="42.6" height="30.6" rx="3" fill="#f7f8fa" stroke="#b9c0c7" stroke-width="1"/><path d="M4 26L14 12L41 12L31 26z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.1"/><path d="M15 21L19 15L29 15L25 21z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.1"/><path d="M8 7L22 7" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M24 7L19.2 4.4L19.2 9.6z" fill="#1f6fd0"/><path d="M6 7L10.8 9.6L10.8 4.4z" fill="#1f6fd0"/><path d="M33 23L38 15" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M39.1 13.3L34.3 16L38.7 18.8z" fill="#1f6fd0"/><path d="M31.9 24.7L36.7 22L32.3 19.2z" fill="#1f6fd0"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/revolute.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 44 32" width="44" height="32" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect x="0.7" y="0.7" width="42.6" height="30.6" rx="3" fill="#f7f8fa" stroke="#b9c0c7" stroke-width="1"/><rect x="8" y="21" width="14" height="5" rx="0" fill="#d4d9de" stroke="#6b7278" stroke-width="1.1"/><path d="M13 24L13 19L32 11L34 15L17 24z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.1"/><circle cx="15" cy="21.5" r="2.4" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M19.7 4.1L22.6 5.2L25.3 6.8L27.7 8.8" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M25.3 6.8L29.7 11.2" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M31.2 12.6L29.6 7.3L25.9 11z" fill="#1f6fd0"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/slider.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 44 32" width="44" height="32" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect x="0.7" y="0.7" width="42.6" height="30.6" rx="3" fill="#f7f8fa" stroke="#b9c0c7" stroke-width="1"/><rect x="5" y="20" width="34" height="5" rx="0" fill="#d4d9de" stroke="#6b7278" stroke-width="1.1"/><rect x="16" y="12" width="12" height="8" rx="0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.1"/><path d="M8 7L36 7" fill="none" stroke="#1f6fd0" stroke-width="1.6"/><path d="M38 7L33.2 4.4L33.2 9.6z" fill="#1f6fd0"/><path d="M6 7L10.8 9.6L10.8 4.4z" fill="#1f6fd0"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M43.8 285.2L58.8 260.8L107.8 268.2L107.8 304.2L92.8 328.7L43.8 321.2z" fill="#545c64" stroke="#6b7278" stroke-width="1.3"/><path d="M43.8 285.3L92.8 292.7L107.8 268.2L58.8 260.8z" fill="#6a747e" stroke="#6b7278" stroke-width="1.3"/><path d="M65.1 399.3L74.4 400.8L74.4 318.4L65.1 316.9z" fill="#91b5dd" stroke="#6b7278" stroke-width="1.3"/><path d="M74.4 400.8L118.7 328.4L118.7 246L74.4 318.4z" fill="#7f9fc3" stroke="#6b7278" stroke-width="1.3"/><path d="M65.1 316.9L74.4 318.4L118.7 246L109.3 244.6z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M66.1 259.9L66.5 258.4L67.8 257.1L70 255.9L72.7 255.2L75.7 255L78.7 255.2L81.4 255.8L83.6 256.9L85.1 258.3L85.6 259.8L85.6 276.7L85.2 278.2L83.8 279.6L81.7 280.6L79 281.4L76 281.6L73 281.4L70.2 280.8L68 279.7L66.6 278.3L66.1 276.8z" fill="#a0a4a8" stroke="#6b7278" stroke-width="1.3"/><path d="M85.2 261.3L85.6 259.8L85.1 258.3L83.6 256.9L81.4 255.8L78.7 255.2L75.7 255L72.7 255.2L70 255.9L67.8 257L66.5 258.4L66.1 259.9L66.6 261.4L68 262.8L70.2 263.8L73 264.5L76 264.7L79 264.5L81.7 263.7L83.8 262.6z" fill="#c9ced3" stroke="#6b7278" stroke-width="1.3"/><path d="M78.7 259.4L851 377.5" fill="none" stroke="#30363c" stroke-width="3.2"/><path d="M80.9 341.7L780.9 448.7L780.9 427.5L80.9 320.5z" fill="#c5c9ce" stroke="#6b7278" stroke-width="1.3"/><path d="M780.9 448.7L795.1 425.3L795.1 404.2L780.9 427.5z" fill="#adb1b6" stroke="#6b7278" stroke-width="1.3"/><path d="M80.9 320.5L780.9 427.5L795.1 404.2L95.1 297.2z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3"/><path d="M80.9 331.1L780.9 438.1" fill="none" stroke="#8b939b" stroke-width="4"/><path d="M73 268.7L845.3 386.8" fill="none" stroke="#30363c" stroke-width="3.2"/><path d="M333.7 382.6L462 402.2L462 395.9L333.7 376.3z" fill="#83acdb" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3" fill-opacity="0.5"/><path d="M462 402.2L507.7 327.6L507.7 321.2L462 395.9z" fill="#7397c1" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3" fill-opacity="0.5"/><path d="M333.7 376.3L462 395.9L507.7 321.2L379.4 301.6z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 3" fill-opacity="0.5"/><path d="M278.3 369.2L278.9 367.1L280.7 365.2L283.6 363.7L287.3 362.8L291.5 362.4L295.6 362.7L299.4 363.6L302.4 365.1L304.4 366.9L305.1 369L305.1 378.5L304.5 380.6L302.7 382.4L299.8 384L296.1 384.9L291.9 385.3L287.8 385L284 384.1L281 382.6L279 380.8L278.3 378.7z" fill="#363c43" stroke="#6b7278" stroke-width="1.3"/><path d="M304.5 371.1L305.1 369L304.4 366.9L302.4 365.1L299.4 363.6L295.6 362.7L291.5 362.4L287.3 362.7L283.6 363.7L280.7 365.2L278.9 367.1L278.3 369.2L279 371.3L281 373.1L284 374.6L287.8 375.5L291.9 375.8L296.1 375.4L299.8 374.5L302.7 372.9z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M371.6 383.5L372.2 381.4L374.1 379.5L377 378L380.7 377L384.8 376.6L389 376.9L392.7 377.9L395.8 379.3L397.7 381.2L398.5 383.2L398.5 392.8L397.9 394.8L396 396.7L393.1 398.2L389.4 399.2L385.3 399.6L381.1 399.3L377.4 398.4L374.3 396.9L372.4 395.1L371.6 393z" fill="#363c43" stroke="#6b7278" stroke-width="1.3"/><path d="M397.9 385.3L398.5 383.2L397.7 381.2L395.8 379.3L392.7 377.9L389 376.9L384.8 376.7L380.7 377L377 378L374.1 379.5L372.2 381.4L371.6 383.5L372.4 385.5L374.3 387.4L377.3 388.9L381.1 389.8L385.3 390.1L389.4 389.7L393.1 388.7L396 387.2z" fill="#444c54" stroke="#6b7278" stroke-width="1.3"/><path d="M261.4 371.6L389.7 391.2L389.7 384.8L261.4 365.2z" fill="#91b5dd" stroke="#1f6fd0" stroke-width="2.6"/><path d="M389.7 391.2L435.4 316.5L435.4 310.2L389.7 384.8z" fill="#7f9fc3" stroke="#1f6fd0" stroke-width="2.6"/><path d="M261.4 365.2L389.7 384.8L435.4 310.2L307 290.6z" fill="#9cc3ee" stroke="#1f6fd0" stroke-width="2.6"/><path d="M286.9 345.2L287 344.1L288.1 343.1L289.9 342.5L292.1 342.4L294.1 342.7L295.7 343.4L296.5 344.4L296.5 346.5L296.4 347.6L295.3 348.6L293.5 349.2L291.4 349.3L289.3 349L287.7 348.3L286.9 347.3z" fill="#474f57" stroke="#6b7278" stroke-width="1.3"/><path d="M296.4 345.5L296.5 344.4L295.7 343.4L294.1 342.7L292.1 342.4L289.9 342.5L288.1 343.1L287 344.1L286.9 345.2L287.7 346.2L289.3 346.9L291.4 347.2L293.5 347.1L295.3 346.4z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M311.1 305.5L311.3 304.4L312.4 303.5L314.2 302.9L316.3 302.7L318.4 303L320 303.8L320.8 304.8L320.8 306.9L320.6 307.9L319.6 308.9L317.8 309.5L315.6 309.7L313.5 309.4L311.9 308.6L311.1 307.6z" fill="#474f57" stroke="#6b7278" stroke-width="1.3"/><path d="M320.6 305.8L320.8 304.8L320 303.7L318.4 303L316.3 302.7L314.2 302.9L312.4 303.5L311.3 304.4L311.1 305.5L311.9 306.5L313.5 307.2L315.6 307.6L317.8 307.4L319.6 306.8z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M380.2 359.4L380.4 358.4L381.5 357.4L383.2 356.8L385.4 356.6L387.5 356.9L389.1 357.7L389.9 358.7L389.9 360.8L389.7 361.9L388.6 362.8L386.8 363.4L384.7 363.6L382.6 363.3L381 362.6L380.2 361.5z" fill="#474f57" stroke="#6b7278" stroke-width="1.3"/><path d="M389.7 359.8L389.9 358.7L389.1 357.7L387.5 356.9L385.4 356.6L383.3 356.8L381.5 357.4L380.4 358.3L380.2 359.4L381 360.4L382.6 361.2L384.7 361.5L386.8 361.3L388.6 360.7z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M404.5 319.8L404.6 318.7L405.7 317.7L407.5 317.1L409.6 317L411.7 317.3L413.3 318L414.1 319L414.1 321.1L414 322.2L412.9 323.2L411.1 323.8L408.9 323.9L406.9 323.6L405.3 322.9L404.5 321.9z" fill="#474f57" stroke="#6b7278" stroke-width="1.3"/><path d="M414 320.1L414.1 319L413.3 318L411.7 317.3L409.7 317L407.5 317.1L405.7 317.7L404.6 318.7L404.5 319.8L405.3 320.8L406.9 321.5L408.9 321.8L411.1 321.7L412.9 321z" fill="#59636d" stroke="#6b7278" stroke-width="1.3"/><path d="M774.5 507.8L783.8 509.2L783.8 426.8L774.5 425.4z" fill="#91b5dd" stroke="#6b7278" stroke-width="1.3"/><path d="M783.8 509.2L828 436.9L828 354.5L783.8 426.8z" fill="#7f9fc3" stroke="#6b7278" stroke-width="1.3"/><path d="M774.5 425.4L783.8 426.8L828 354.5L818.7 353z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M813 400.1L866.7 408.3L866.7 402L813 393.7z" fill="#91b5dd" stroke="#6b7278" stroke-width="1.3"/><path d="M866.7 408.3L881 385L881 378.6L866.7 402z" fill="#7f9fc3" stroke="#6b7278" stroke-width="1.3"/><path d="M813 393.7L866.7 402L881 378.6L827.3 370.4z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3"/><path d="M838.4 373.8L838.8 372.3L840.2 370.9L842.3 369.8L845 369.1L848 368.8L851 369L853.8 369.7L856 370.8L857.4 372.1L857.9 373.6L857.9 386.3L857.5 387.8L856.2 389.2L854 390.3L851.4 391L848.4 391.2L845.3 391L842.6 390.4L840.4 389.3L839 387.9L838.4 386.4z" fill="#a0a4a8" stroke="#6b7278" stroke-width="1.3"/><path d="M857.5 375.1L857.9 373.6L857.4 372.1L856 370.7L853.8 369.7L851 369L848 368.8L845 369.1L842.3 369.8L840.2 370.9L838.8 372.3L838.4 373.8L838.9 375.3L840.4 376.6L842.6 377.7L845.3 378.4L848.3 378.6L851.4 378.3L854.1 377.6L856.2 376.5z" fill="#c9ced3" stroke="#6b7278" stroke-width="1.3"/><path d="M88 283.5L788 390.5" fill="none" stroke="#1f6fd0" stroke-width="1.5" stroke-dasharray="12 4 3 4"/><path d="M390.5 393.9L501.4 410.9" fill="none" stroke="#1f6fd0" stroke-width="3"/><path d="M504.3 411.3L495.1 405.4L493.7 414.2z" fill="#1f6fd0"/><path d="M124.3 377.6L124.3 403.6" fill="none" stroke="#444" stroke-width="1.3"/><rect x="114.2" y="405.6" width="20.3" height="23" rx="3" fill="#fff" stroke="none"/><text x="124.3" y="421.6" fill="#222" font-size="13" text-anchor="middle">0</text><path d="M707.7 466.8L707.7 492.8" fill="none" stroke="#444" stroke-width="1.3"/><rect x="681.8" y="494.8" width="51.8" height="23" rx="3" fill="#fff" stroke="none"/><text x="707.7" y="510.8" fill="#222" font-size="13" text-anchor="middle">500 mm</text><rect x="290.4" y="233.7" width="64.4" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="322.6" y="249.7" fill="#222" font-size="13" text-anchor="middle">Carriage</text><path d="M322.6 257.7L322.6 297.7" fill="none" stroke="#1f6fd0" stroke-width="1.3"/><rect x="611.4" y="316.3" width="108.6" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="665.7" y="332.3" fill="#222" font-size="13" text-anchor="middle">Rail · top edge</text><path d="M665.7 340.3L659.7 396.3" fill="none" stroke="#1f6fd0" stroke-width="1.3"/></svg>
\ No newline at end of file
```
