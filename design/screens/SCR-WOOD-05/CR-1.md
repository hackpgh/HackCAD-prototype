---
id: SCR-WOOD-05.CR-1
target: SCR-WOOD-05
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 9f4b4d06c186
to: 15ff9dc03bf0
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/endgrain.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 244 72" width="244" height="72" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="244" height="72" fill="#f1f3f5"/><svg x="8" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="38" r="16"/><circle cx="28.5" cy="38" r="24"/><circle cx="28.5" cy="38" r="32"/><circle cx="28.5" cy="38" r="40"/><circle cx="28.5" cy="38" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="36" y="62" text-anchor="middle" fill="#222" >rings up</text><svg x="65" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="-8" r="16"/><circle cx="28.5" cy="-8" r="24"/><circle cx="28.5" cy="-8" r="32"/><circle cx="28.5" cy="-8" r="40"/><circle cx="28.5" cy="-8" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="93" y="62" text-anchor="middle" fill="#222" >rings down</text><svg x="122" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="38" r="16"/><circle cx="28.5" cy="38" r="24"/><circle cx="28.5" cy="38" r="32"/><circle cx="28.5" cy="38" r="40"/><circle cx="28.5" cy="38" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="150" y="62" text-anchor="middle" fill="#222" >rings up</text><svg x="179" y="14" width="57" height="30" viewBox="0 0 57 30"><rect x=".7" y=".7" width="55.6" height="28.6" fill="#c8ac8b"/><g fill="none" stroke="#8a6b4b" stroke-width="1.2"><circle cx="28.5" cy="-8" r="16"/><circle cx="28.5" cy="-8" r="24"/><circle cx="28.5" cy="-8" r="32"/><circle cx="28.5" cy="-8" r="40"/><circle cx="28.5" cy="-8" r="48"/></g><rect x=".7" y=".7" width="55.6" height="28.6" fill="none" stroke="#6b7278" stroke-width="1.4"/></svg><text font-size="10" x="207" y="62" text-anchor="middle" fill="#222" >rings down</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,54 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "coffee table — HackCAD", id: "SCR-WOOD-05", device: .wide)
+
+AppWindow(selected: "4 boards", hint: "Drag a joint between two boards to change their widths") tools: {
+  WoodTools(active: "Panel from boards")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Leg × 4") { WoodChip(process: "cut") }
+        TreeWidgetItem("Aprons × 4") { WoodChip(process: "cut") }
+        TreeWidgetItem("Top (4 boards)") { WoodChip(process: "cut", on: true) }.selected()
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  LibraryShelves()
+} viewport: {
+  Viewport(picture: "SCR-WOOD-05/viewport.svg", cube: "shared/cube-iso.svg")
+} right: {
+  Label("Properties")
+  VBoxLayout(spacing: 10) {
+    HStack(spacing: 8) { Text("Panel from boards").font(.headline); Callout(1) }
+    FormLayout {
+      FormRow("Length:") { LineEdit("44 in").state(.focused) }
+      FormRow("Width:") { LineEdit("22 in") }
+      FormRow("Stock:") { ComboBox(items: ["Walnut 4/4 (3/4 in)"], currentText: "Walnut 4/4 (3/4 in)") }
+    }
+    .id("E1")
+    Separator()
+    HStack(spacing: 8) { Text("Board width").bold(); Callout(2) }
+    VStack(alignment: .leading, spacing: 4) {
+      LineEdit("about 5 1/2 in")
+      Text("4 boards, 5 1/2 in each").foregroundStyle(.secondary)
+    }
+    .id("E2")
+    Separator()
+    HStack(spacing: 8) { Text("Board ends").bold(); Callout(3) }
+    VStack(alignment: .leading, spacing: 4) {
+      Image("SCR-WOOD-05/endgrain.svg").frame(width: 244, height: 72)
+      Text("Alternating rings keep the top flatter").foregroundStyle(.secondary)
+    }
+    .id("E3")
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Aprons"); Step(label: "Joinery"); Step(label: "Top · preview", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M311.3 181.4L313.3 188.1L311.3 192.6L313.3 197.1L314.7 209.4L312.1 220.6L317.3 321.4L315.5 322.5L315.5 329.8A9.5 5.5 0 0 0 334.5 329.8L334.5 329.8L334.5 322.5L332.7 321.4L337.9 220.6L335.3 209.4L336.7 197.1L338.7 192.6L336.7 188.1L338.7 181.4z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3"/><path d="M311.3 181.4A13.7 7.9 0 0 0 338.7 181.4" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M313.3 188.1A11.7 6.7 0 0 0 336.7 188.1" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M311.3 192.6A13.7 7.9 0 0 0 338.7 192.6" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M313.3 197.1A11.7 6.7 0 0 0 336.7 197.1" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M314.7 209.4A10.3 5.9 0 0 0 335.3 209.4" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M312.1 220.6A12.9 7.4 0 0 0 337.9 220.6" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M317.3 321.4A7.7 4.4 0 0 0 332.7 321.4" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M315.5 322.5A9.5 5.5 0 0 0 334.5 322.5" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M325 112.8L346.8 125.4L325 138L303.2 125.4z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M303.2 181.4L325 194L325 138L303.2 125.4z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M346.8 181.4L325 194L325 138L346.8 125.4z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M687.1 398.4L689.2 405.1L687.1 409.6L689.2 414.1L690.6 426.4L688 437.6L693.2 538.4L691.4 539.5L691.4 546.8A9.5 5.5 0 0 0 710.3 546.8L710.3 546.8L710.3 539.5L708.5 538.4L713.7 437.6L711.1 426.4L712.5 414.1L714.6 409.6L712.5 405.1L714.6 398.4z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3"/><path d="M687.1 398.4A13.7 7.9 0 0 0 714.6 398.4" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M689.2 405.1A11.7 6.7 0 0 0 712.5 405.1" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M687.1 409.6A13.7 7.9 0 0 0 714.6 409.6" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M689.2 414.1A11.7 6.7 0 0 0 712.5 414.1" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M690.6 426.4A10.3 5.9 0 0 0 711.1 426.4" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M688 437.6A12.9 7.4 0 0 0 713.7 437.6" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M693.2 538.4A7.7 4.4 0 0 0 708.5 538.4" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M691.4 539.5A9.5 5.5 0 0 0 710.3 539.5" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M700.8 329.8L722.7 342.4L700.8 355L679 342.4z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M679 398.4L700.8 411L700.8 355L679 342.4z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M722.7 398.4L700.8 411L700.8 355L722.7 342.4z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M342.9 127.6L697 332L689.7 336.2L335.7 131.8z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M335.7 176.6L689.7 381L689.7 336.2L335.7 131.8z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M697 376.8L689.7 381L689.7 336.2L697 332z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M307.1 127.6L314.3 131.8L173.7 213L166.4 208.8z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M166.4 253.6L173.7 257.8L173.7 213L166.4 208.8z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M314.3 176.6L173.7 257.8L173.7 213L314.3 131.8z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M148.8 275.2L150.9 281.9L148.8 286.4L150.9 290.9L152.3 303.2L149.6 314.4L154.9 415.2L153.1 416.3L153.1 423.6A9.5 5.5 0 0 0 172 423.6L172 423.6L172 416.3L170.2 415.2L175.4 314.4L172.8 303.2L174.2 290.9L176.3 286.4L174.2 281.9L176.3 275.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3"/><path d="M148.8 275.2A13.7 7.9 0 0 0 176.3 275.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M150.9 281.9A11.7 6.7 0 0 0 174.2 281.9" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M148.8 286.4A13.7 7.9 0 0 0 176.3 286.4" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M150.9 290.9A11.7 6.7 0 0 0 174.2 290.9" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M152.3 303.2A10.3 5.9 0 0 0 172.8 303.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M149.6 314.4A12.9 7.4 0 0 0 175.4 314.4" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M154.9 415.2A7.7 4.4 0 0 0 170.2 415.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M153.1 416.3A9.5 5.5 0 0 0 172 416.3" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M162.5 206.6L184.4 219.2L162.5 231.8L140.7 219.2z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M140.7 275.2L162.5 287.8L162.5 231.8L140.7 219.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M184.4 275.2L162.5 287.8L162.5 231.8L184.4 219.2z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M687.3 347.2L694.5 351.4L553.9 432.6L546.6 428.4z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M546.6 473.2L553.9 477.4L553.9 432.6L546.6 428.4z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M694.5 396.2L553.9 477.4L553.9 432.6L694.5 351.4z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M171.3 226.8L525.3 431.2L520.4 434L166.4 229.6z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M166.4 274.4L520.4 478.8L520.4 434L166.4 229.6z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M525.3 476L520.4 478.8L520.4 434L525.3 431.2z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M524.7 492.2L526.7 498.9L524.7 503.4L526.7 507.9L528.1 520.2L525.5 531.4L530.7 632.2L528.9 633.3L528.9 640.6A9.5 5.5 0 0 0 547.8 640.6L547.8 640.6L547.8 633.3L546.1 632.2L551.3 531.4L548.7 520.2L550 507.9L552.1 503.4L550 498.9L552.1 492.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3"/><path d="M524.7 492.2A13.7 7.9 0 0 0 552.1 492.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M526.7 498.9A11.7 6.7 0 0 0 550 498.9" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M524.7 503.4A13.7 7.9 0 0 0 552.1 503.4" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M526.7 507.9A11.7 6.7 0 0 0 550 507.9" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M528.1 520.2A10.3 5.9 0 0 0 548.7 520.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M525.5 531.4A12.9 7.4 0 0 0 551.3 531.4" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M530.7 632.2A7.7 4.4 0 0 0 546.1 632.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M528.9 633.3A9.5 5.5 0 0 0 547.8 633.3" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M538.4 423.6L560.2 436.2L538.4 448.8L516.6 436.2z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M516.6 492.2L538.4 504.8L538.4 448.8L516.6 436.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M560.2 492.2L538.4 504.8L538.4 448.8L560.2 436.2z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M325 87.6L751.8 334L698.4 364.8L271.7 118.4z" fill="#bf9f7c" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M271.7 126.8L698.4 373.2L698.4 364.8L271.7 118.4z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M751.8 342.4L698.4 373.2L698.4 364.8L751.8 334z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M321.1 101L453 181.7L605.3 261.8L727.5 336.8" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M306.6 109.4L438.5 190.1L590.8 270.2L713 345.2" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M294 116.7L425.9 197.4L578.1 277.4L700.4 352.5" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M271.7 118.4L698.4 364.8L645.1 395.6L218.3 149.2z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M218.3 157.6L645.1 404L645.1 395.6L218.3 149.2z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M698.4 373.2L645.1 404L645.1 395.6L698.4 364.8z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M267.8 131.8L399.7 212.5L552 292.6L674.2 367.6" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M253.2 140.2L385.1 220.9L537.4 301L659.6 376" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M240.6 147.5L372.5 228.2L524.8 308.2L647 383.3" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M218.3 149.2L645.1 395.6L591.7 426.4L165 180z" fill="#bf9f7c" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M165 188.4L591.7 434.8L591.7 426.4L165 180z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M645.1 404L591.7 434.8L591.7 426.4L645.1 395.6z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M214.4 162.6L346.3 243.3L498.6 323.4L620.8 398.4" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M199.9 171L331.8 251.7L484.1 331.8L606.3 406.8" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M187.3 178.3L319.2 259L471.5 339L593.7 414.1" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M165 180L591.7 426.4L538.4 457.2L111.6 210.8z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M111.6 219.2L538.4 465.6L538.4 457.2L111.6 210.8z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M591.7 434.8L538.4 465.6L538.4 457.2L591.7 426.4z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M161.1 193.4L293 274.1L445.3 354.2L567.5 429.2" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M146.5 201.8L278.4 282.5L430.7 362.6L552.9 437.6" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M133.9 209.1L265.8 289.8L418.1 369.8L540.3 444.9" fill="none" stroke="#a5876a" stroke-width=".8"/><path d="M325 87.6L751.8 334L538.4 457.2L111.6 210.8z" fill="#1f6fd0" fill-opacity=".14" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 3"/><path d="M111.6 219.2L538.4 465.6L538.4 457.2L111.6 210.8z" fill="#1f6fd0" fill-opacity=".14" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 3"/><path d="M751.8 342.4L538.4 465.6L538.4 457.2L751.8 334z" fill="#1f6fd0" fill-opacity=".14" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 3"/><path d="M218.3 149.2L645.1 395.6" fill="none" stroke="#1f6fd0" stroke-width="3"/><circle cx="412.3" cy="261.2" r="6" fill="#fff" stroke="#1f6fd0" stroke-width="2.5"/><path d="M417.3 252.2L428.3 233.2" fill="none" stroke="#1f6fd0" stroke-width="2"/><path d="M407.3 270.2L396.3 289.2" fill="none" stroke="#1f6fd0" stroke-width="2"/><path d="M85.6 265.2L512.4 511.6" fill="none" stroke="#444"/><path d="M82.6 260.2L88.6 270.2" fill="none" stroke="#444"/><path d="M509.4 506.6L515.4 516.6" fill="none" stroke="#444"/><rect x="327" y="407" width="46.5" height="21" rx="3" fill="#fff" /><text x="350.2" y="422" text-anchor="middle" fill="#222" >44 in</text><path d="M777.8 368.4L564.4 491.6" fill="none" stroke="#444"/><path d="M774.8 373.4L780.8 363.4" fill="none" stroke="#444"/><path d="M561.4 496.6L567.4 486.6" fill="none" stroke="#444"/><rect x="647.8" y="419" width="46.5" height="21" rx="3" fill="#fff" /><text x="671.1" y="434" text-anchor="middle" fill="#222" >22 in</text><rect x="643.6" y="304.8" width="46.5" height="21" rx="3" fill="#fff" /><text x="666.9" y="319.8" text-anchor="middle" fill="#222" >5 1/2</text><rect x="590.3" y="335.6" width="46.5" height="21" rx="3" fill="#fff" /><text x="613.6" y="350.6" text-anchor="middle" fill="#222" >5 1/2</text><rect x="537" y="366.4" width="46.5" height="21" rx="3" fill="#fff" /><text x="560.2" y="381.4" text-anchor="middle" fill="#222" >5 1/2</text><rect x="483.6" y="397.2" width="46.5" height="21" rx="3" fill="#fff" /><text x="506.9" y="412.2" text-anchor="middle" fill="#222" >5 1/2</text></svg>
\ No newline at end of file
```
