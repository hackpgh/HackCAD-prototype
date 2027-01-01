---
id: DLG-MOTION-06.CR-2
target: DLG-MOTION-06
kind: correction
version: pending
date: 2027-01-01
issue: 114
summary: "as built (#114): a panel in Assembly with what was counted, a field for a typed weight and what to know, states for not clear and working out, no colour unless it is sure, and the range stated for a number of mechanisms"
pins: [definition@0.12.4]
from: 71e3e64336fd
to: c3d7daf4650e
---

## Clauses

@ E1 edit
~ Weight bar | moving part and spring range | [-The-]{+"Weight of Lift panel", a bar with the+} range [-drawn-]{+in+} [-as-]{+green,+} [-a-]{+amber+} [-band-]{+from+} [-with-]{+half of its lower end, red below and above,+} the weight as a{+ black+} marker, and the numbers "10.2 lb · range 14 to 22 [-lb"-]{+lb". Above it the mechanism, how many of it are in use and for how many its range is stated: "Lift-top mechanism, spring assist · 2 in use, range for 2"+}
@ E2 replace
- What it means | result | "The panel is lighter than the spring range, so it would rise a little on its own."
+ What it means | result | In a frame of the result's colour: the result in two or three words, "Lift panel is lighter than the spring range, so it would rise a little on its own.", then "Calculated. What will stand on it isn't counted." and, for a mechanism with made-up figures, "The range is made up, as an example: use the one of your maker."
@ E3 edit
~ Suggestion | library | "Use [-the-]{+Lift-top mechanism,+} light-duty[- mechanism-] (its range includes 10.2 lb)" as a [-button-]{+button, or which range to look for when nothing in the library fits; shown while the result is not green+}
@ E4 edit
~ Mounting rules | library part | The [-maker's-]{+rules+} [-rules,-]{+of the library part,+} such as "Set back 1 1/2 in from the front edge"
@ E5 insert after E4
+ What was counted | lifted parts | Each part with its weight and its material, such as "Lift panel: 10.2 lb, typed density"
@ E6 insert after E5
+ Type a weight | member | A lifted part from a list, a field for what the scales say of one of them, and "Set"; 0 takes the weight from the material again
@ E7 insert after E6
+ Good to know | result | What the figures rest on and what was left out: an example or not, average densities, references by name, screws, glue and finish, and what will stand on it
@ S1 edit
~ state good: [-the-]{+every+} weight{+ that it may have+} is in range → green [-band,-]{+frame,+} check mark and "Good match"
@ S2 edit
~ state poor: [-outside-]{+lighter than+} the range, but [-not-]{+at+} [-dangerous-]{+least half of its lower end+} → amber [-with an-]{+frame,+} exclamation circle{+ and "Too light"+}
@ S3 replace
- state bad: too heavy, or far too light → red with a warning triangle
+ state bad: heavier than the range, or lighter than half of its lower end → red frame, warning triangle and "Too heavy" or "Much too light"
@ S4 edit
~ state unknown:{+ a lifted part has+} no material {+or no density +}→{+ no colour,+} "Weight [-unknown.-]{+unknown"+} [-Set-]{+and "Set+} a material for Lift panel."
@ S5 insert after S4
+ state not clear: the range is stated for another number of mechanisms than are in use, a part rests on something else too, or the weight is not exact enough → no colour, "Not clear" and the reason
@ S6 insert after S5
+ state working out: the parts are being rebuilt or looked at → no colour and no weight, "Working out the weight…"
@ I1 edit
~ entry: opens when a part with a spring range is [-inserted,-]{+inserted in Assembly+} and {+no other panel is in use, +}from{+ "Lift mechanism…" in+} its right-click menu{+ in the tree, and by a click on its warning in the Joints list+}
@ I2 insert after I1
+ The suggestion takes the place of every mechanism that lifts the same part, as one step of Undo; where the mounting pattern is another one, the new ones stay where the old ones were, without joints, and the panel says to place and join them again
@ A1 edit
~ The result word is always shown beside the bar, and is read out {+with its sentence +}when it changes

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,6 +5,6 @@
 
-AppWindow(type: "Woodworking", selected: "Lift mechanism (pair)", hint: "The top is see-through while you place hardware underneath") tools: {
-  ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part", checked: true)
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "Woodworking", selected: "Lift-top mechanism, spring assist × 2", hint: "Weigh what the mechanism lifts before you trust it") tools: {
+  AssemblyTools(on: "")
 } left: {
-  Label("Model tree")
+  Label("Assembly tree")
   TreeWidget {
@@ -14,7 +14,11 @@
     TreeWidgetItem("Fixed panel") { ProcessChip(process: "cut") }
-    TreeWidgetItem("Lift mechanism") { ProcessChip(process: "bought", on: true) }.selected()
+    TreeWidgetItem("Lift-top mechanism × 2") { ProcessChip(process: "bought", on: true) }.selected()
   }
   .frame(maxHeight: .infinity)
-  Label("Library")
-  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware").selected() }
+  Label("Joints of the assembly")
+  VStack(alignment: .leading, spacing: 2) {
+    JointRow(mark: "fixed", name: "Lift-top mechanism to Apron", detail: "Fixed")
+    JointRow(mark: "fixed", name: "Lift panel to Lift-top mechanism", detail: "Fixed")
+  }
+  .padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
 } viewport: {
@@ -24,23 +28,27 @@
     Text("Lift mechanism").bold()
-    Text("Lift-top mechanism, spring assist (pair)").foregroundStyle(.secondary)
-    VStack(alignment: .leading, spacing: 8) {
-      HStack(spacing: 8) { Text("Weight of Lift panel"); Callout(1); Spacer() }
-      VStack(alignment: .leading, spacing: 6) {
-        Image("DLG-MOTION-06/weight.svg").resizable().frame(width: 234, height: 58)
-        Text("10.2 lb · range 14 to 22 lb").bold()
-      }
-      .id("E1")
-      HStack(alignment: .top, spacing: 6) {
-        Image(systemName: "exclamationmark.circle.fill").foregroundStyle(.orange)
-        Text("The panel is lighter than the spring range, so it would rise a little on its own.").id("E2")
-        Callout(2)
-      }
+    Text("Lift-top mechanism, spring assist · 2 in use,\nrange for 2").foregroundStyle(.secondary)
+    VStack(alignment: .leading, spacing: 5) {
+      HStack(spacing: 8) { Text("Weight of Lift panel").bold(); Callout(1); Spacer() }
+      Image("DLG-MOTION-06/weight.svg").resizable().frame(width: 250, height: 36)
+      Text("10.2 lb · range 14 to 22 lb").bold()
     }
-    .padding(8).frame(maxWidth: .infinity, alignment: .leading).border(.orange, width: 2).cornerRadius(4)
+    .id("E1")
+    VStack(alignment: .leading, spacing: 5) {
+      HStack(spacing: 6) { Image(systemName: "exclamationmark.circle").foregroundStyle(.orange); Text("Too light").bold(); Callout(2); Spacer() }
+      Text("Lift panel is lighter than the spring range, so it would rise a little on its own.")
+      Text("Calculated. What will stand on it isn't counted. The range is made up, as an example: use the one of your maker.")
+    }
+    .padding(8).frame(maxWidth: .infinity, alignment: .leading).border(.orange, width: 2).cornerRadius(4).id("E2")
     HStack(spacing: 8) { Text("Suggestion").bold(); Callout(3) }
-    PushButton("Use the light-duty mechanism\n(its range includes 10.2 lb)", default: true).frame(width: 256, height: 42).id("E3")
-    Separator()
+    PushButton("Use Lift-top mechanism, light-duty\n(its range includes 10.2 lb)").frame(width: 256, height: 42).id("E3")
     HStack(spacing: 8) { Text("Mounting rules").bold(); Callout(4) }
-    VStack(alignment: .leading, spacing: 5) { Text("Set back 1 1/2 in from the front edge"); Text("Base plates on the inside of the side aprons") }.id("E4")
+    VStack(alignment: .leading, spacing: 3) { Text("Set back 1 1/2 in from the front edge"); Text("Base plates on the inside of the side aprons") }.id("E4")
+    HStack(spacing: 8) { Text("What was counted").bold(); Callout(5) }
+    Text("Lift panel: 10.2 lb, typed density").id("E5")
+    HStack(spacing: 8) { Text("Type a weight").bold(); Callout(6) }
+    VStack(alignment: .leading, spacing: 4) { ComboBox(items: ["Lift panel"], currentText: "Lift panel"); HStack(spacing: 6) { LineEdit("0.00 lb"); PushButton("Set") } }.id("E6")
+    HStack(spacing: 8) { Text("Good to know").bold(); Callout(7) }
+    Text("This mechanism is an example with made-up figures, not a product. …").id("E7")
     Spacer()
+    HStack { Spacer(); PushButton("Close") }
     PanelEnd()
@@ -49,3 +57,3 @@
 } history: {
-  Step(label: "Legs"); Step(label: "Aprons"); Step(label: "Top"); Step(label: "Split"); Step(label: "Lift mechanism · preview", state: "active"); RollbackBar()
+  Step(label: "Legs"); Step(label: "Aprons"); Step(label: "Top"); Step(label: "Split"); Step(label: "Lift-top mechanism × 2"); RollbackBar()
 }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Compares the part on the screen with the hardware to be bought.
+
+The panel stays open beside the model and follows every change of it. It shows a colour only when nothing of the weight is unknown, left out or older than the model on the screen, because a wrong green can let a heavy top fall on a hand. A mechanism of the library is one piece, while makers state the range for a pair, so the panel always says both numbers. The two lift-top mechanisms of the library are examples with made-up figures.
--- a/viewport.svg
+++ b/viewport.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M243.9 259.5L269.2 265.4L269.2 214.2L243.9 208.3z" fill="#c8beab" stroke="#6b7278" stroke-width="1.3"/><path d="M269.2 265.4L283.7 255.1L283.7 204L269.2 214.2z" fill="#b1a896" stroke="#6b7278" stroke-width="1.3"/><path d="M243.9 208.3L269.2 214.2L283.7 204L258.5 198.1z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M250.4 257.3L254.9 267.5L249.8 272.7L254.3 279.8L250.4 298.2L256 339.2L252.6 347.4L254.9 359.6L272.8 359.6L275 347.4L271.7 339.2L277.3 298.2L273.3 279.8L277.8 272.7L272.8 267.5L277.3 257.3z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M274.8 256.3L670.5 349.3L670.5 303.2L274.8 210.3z" fill="#ac997a" stroke="#6b7278" stroke-width="1.3"/><path d="M670.5 349.3L675 346.1L675 300.1L670.5 303.2z" fill="#97876c" stroke="#6b7278" stroke-width="1.3"/><path d="M274.8 210.3L670.5 303.2L675 300.1L279.2 207.1z" fill="#b9a584" stroke="#6b7278" stroke-width="1.3"/><path d="M157.6 322.5L165.4 324.3L165.4 278.2L157.6 276.4z" fill="#ac997a" stroke="#6b7278" stroke-width="1.3"/><path d="M165.4 324.3L259.5 258L259.5 212L165.4 278.2z" fill="#97876c" stroke="#6b7278" stroke-width="1.3"/><path d="M157.6 276.4L165.4 278.2L259.5 212L251.7 210.1z" fill="#b9a584" stroke="#6b7278" stroke-width="1.3"/><path d="M664.9 358.3L690.1 364.3L690.1 313.1L664.9 307.2z" fill="#c8beab" stroke="#6b7278" stroke-width="1.3"/><path d="M690.1 364.3L704.7 354L704.7 302.8L690.1 313.1z" fill="#b1a896" stroke="#6b7278" stroke-width="1.3"/><path d="M664.9 307.2L690.1 313.1L704.7 302.8L679.5 296.9z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M671.3 356.2L675.8 366.4L670.8 371.5L675.3 378.7L671.3 397.1L676.9 438L673.6 446.2L675.8 458.5L693.7 458.5L696 446.2L692.6 438L698.2 397.1L694.3 378.7L698.8 371.5L693.7 366.4L698.2 356.2z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M178.2 313.3L183 314.5L183 303.2L178.2 302.1z" fill="#818a93" stroke="#6b7278" stroke-width="1.3"/><path d="M183 314.5L255.8 263.2L255.8 251.9L183 303.2z" fill="#717a82" stroke="#6b7278" stroke-width="1.3"/><path d="M178.2 302.1L183 303.2L255.8 251.9L251 250.8z" fill="#8b959f" stroke="#6b7278" stroke-width="1.3"/><path d="M197 298.5L177.4 279.6" fill="none" stroke="#59636d" stroke-width="6"/><circle cx="197" cy="298.5" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="177.4" cy="279.6" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M225 278.8L205.4 259.8" fill="none" stroke="#59636d" stroke-width="6"/><circle cx="225" cy="278.8" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="205.4" cy="259.8" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M233.2 266.9L236.4 275.6L227.6 268.4L230.8 277.2L222 270L225.2 278.8L216.4 271.5L219.6 280.3L210.8 273.1L214 281.9L205.2 274.7L208.4 283.4L199.6 276.2" fill="none" stroke="#59636d" stroke-width="1.6"/><path d="M562.3 403.5L567.1 404.7L567.1 393.4L562.3 392.3z" fill="#818a93" stroke="#6b7278" stroke-width="1.3"/><path d="M567.1 404.7L639.9 353.4L639.9 342.1L567.1 393.4z" fill="#717a82" stroke="#6b7278" stroke-width="1.3"/><path d="M562.3 392.3L567.1 393.4L639.9 342.1L635.1 341z" fill="#8b959f" stroke="#6b7278" stroke-width="1.3"/><path d="M581.1 388.7L561.5 369.8" fill="none" stroke="#59636d" stroke-width="6"/><circle cx="581.1" cy="388.7" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="561.5" cy="369.8" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M609.1 369L589.5 350" fill="none" stroke="#59636d" stroke-width="6"/><circle cx="609.1" cy="369" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="589.5" cy="350" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M617.3 357.1L620.5 365.8L611.7 358.6L614.9 367.4L606.1 360.2L609.3 369L600.5 361.7L603.7 370.5L594.9 363.3L598.1 372.1L589.3 364.9L592.5 373.6L583.7 366.4" fill="none" stroke="#59636d" stroke-width="1.6"/><path d="M580.5 421.8L588.3 423.6L588.3 377.6L580.5 375.7z" fill="#ac997a" stroke="#6b7278" stroke-width="1.3"/><path d="M588.3 423.6L682.4 357.3L682.4 311.3L588.3 377.6z" fill="#97876c" stroke="#6b7278" stroke-width="1.3"/><path d="M580.5 375.7L588.3 377.6L682.4 311.3L674.6 309.5z" fill="#b9a584" stroke="#6b7278" stroke-width="1.3"/><path d="M165 333.7L560.7 426.6L560.7 380.6L165 287.6z" fill="#ac997a" stroke="#6b7278" stroke-width="1.2" stroke-dasharray="6 4" fill-opacity="0.35"/><path d="M560.7 426.6L565.2 423.4L565.2 377.4L560.7 380.6z" fill="#97876c" stroke="#6b7278" stroke-width="1.2" stroke-dasharray="6 4" fill-opacity="0.35"/><path d="M165 287.6L560.7 380.6L565.2 377.4L169.5 284.5z" fill="#b9a584" stroke="#6b7278" stroke-width="1.2" stroke-dasharray="6 4" fill-opacity="0.35"/><path d="M135.3 336L160.5 341.9L160.5 290.8L135.3 284.9z" fill="#c8beab" stroke="#6b7278" stroke-width="1.3"/><path d="M160.5 341.9L175.1 331.7L175.1 280.5L160.5 290.8z" fill="#b1a896" stroke="#6b7278" stroke-width="1.3"/><path d="M135.3 284.9L160.5 290.8L175.1 280.5L149.9 274.6z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M141.7 333.8L146.2 344.1L141.2 349.2L145.7 356.4L141.7 374.8L147.3 415.7L144 423.9L146.2 436.2L164.1 436.2L166.4 423.9L163 415.7L168.6 374.8L164.7 356.4L169.2 349.2L164.1 344.1L168.6 333.8z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M556.3 434.9L581.5 440.8L581.5 389.6L556.3 383.7z" fill="#c8beab" stroke="#6b7278" stroke-width="1.3"/><path d="M581.5 440.8L596 430.5L596 379.4L581.5 389.6z" fill="#b1a896" stroke="#6b7278" stroke-width="1.3"/><path d="M556.3 383.7L581.5 389.6L596 379.4L570.8 373.5z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M562.7 432.7L567.2 442.9L562.1 448L566.6 455.2L562.7 473.6L568.3 514.6L564.9 522.7L567.2 535L585.1 535L587.3 522.7L584 514.6L589.6 473.6L585.7 455.2L590.1 448L585.1 442.9L589.6 432.7z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M194.3 225.1L679.3 339L679.3 328.7L194.3 214.8z" fill="#c8beab" stroke="#6b7278" stroke-width="1.3"/><path d="M679.3 339L735.3 299.5L735.3 289.3L679.3 328.7z" fill="#b1a896" stroke="#6b7278" stroke-width="1.3"/><path d="M194.3 214.8L679.3 328.7L735.3 289.3L250.3 175.4z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M104.7 288.2L589.7 402.1L589.7 391.8L104.7 278z" fill="#83acdb" stroke="#1f6fd0" stroke-width="2.2" fill-opacity="0.38"/><path d="M589.7 402.1L678.2 339.7L678.2 329.5L589.7 391.8z" fill="#7397c1" stroke="#1f6fd0" stroke-width="2.2" fill-opacity="0.38"/><path d="M104.7 278L589.7 391.8L678.2 329.5L193.2 215.6z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2.2" fill-opacity="0.38"/><rect x="308.1" y="212.8" width="140.1" height="23" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="378.2" y="228.8" fill="#222" font-size="13" text-anchor="middle">Lift panel · 10.2 lb</text><path d="M378.2 236.8L378.2 294.8" fill="none" stroke="#1f6fd0" stroke-width="1.3"/><path d="M589.7 402.1L618.8 408.9" fill="none" stroke="#444" stroke-width="1"/><path d="M581.7 371.3L649.6 387.2" fill="none" stroke="#444" stroke-width="1"/><path d="M609.1 406.6L639.9 384.9" fill="none" stroke="#444" stroke-width="1.3"/><path d="M642.3 383.2L631.5 385.3L636.7 392.7z" fill="#444"/><path d="M606.6 408.4L617.4 406.2L612.2 398.9z" fill="#444"/><rect x="654.9" y="392.9" width="64.4" height="23" rx="3" fill="#fff" stroke="none"/><text x="661.9" y="408.9" fill="#222" font-size="13">1 1/2 in</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M243.9 259.5L269.2 265.4L269.2 214.2L243.9 208.3z" fill="#c8beab" stroke="#6b7278" stroke-width="1.3"/><path d="M269.2 265.4L283.7 255.1L283.7 204L269.2 214.2z" fill="#b1a896" stroke="#6b7278" stroke-width="1.3"/><path d="M243.9 208.3L269.2 214.2L283.7 204L258.5 198.1z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M250.4 257.3L254.9 267.5L249.8 272.7L254.3 279.8L250.4 298.2L256 339.2L252.6 347.4L254.9 359.6L272.8 359.6L275 347.4L271.7 339.2L277.3 298.2L273.3 279.8L277.8 272.7L272.8 267.5L277.3 257.3z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M274.8 256.3L670.5 349.3L670.5 303.2L274.8 210.3z" fill="#ac997a" stroke="#6b7278" stroke-width="1.3"/><path d="M670.5 349.3L675 346.1L675 300.1L670.5 303.2z" fill="#97876c" stroke="#6b7278" stroke-width="1.3"/><path d="M274.8 210.3L670.5 303.2L675 300.1L279.2 207.1z" fill="#b9a584" stroke="#6b7278" stroke-width="1.3"/><path d="M157.6 322.5L165.4 324.3L165.4 278.2L157.6 276.4z" fill="#ac997a" stroke="#6b7278" stroke-width="1.3"/><path d="M165.4 324.3L259.5 258L259.5 212L165.4 278.2z" fill="#97876c" stroke="#6b7278" stroke-width="1.3"/><path d="M157.6 276.4L165.4 278.2L259.5 212L251.7 210.1z" fill="#b9a584" stroke="#6b7278" stroke-width="1.3"/><path d="M664.9 358.3L690.1 364.3L690.1 313.1L664.9 307.2z" fill="#c8beab" stroke="#6b7278" stroke-width="1.3"/><path d="M690.1 364.3L704.7 354L704.7 302.8L690.1 313.1z" fill="#b1a896" stroke="#6b7278" stroke-width="1.3"/><path d="M664.9 307.2L690.1 313.1L704.7 302.8L679.5 296.9z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M671.3 356.2L675.8 366.4L670.8 371.5L675.3 378.7L671.3 397.1L676.9 438L673.6 446.2L675.8 458.5L693.7 458.5L696 446.2L692.6 438L698.2 397.1L694.3 378.7L698.8 371.5L693.7 366.4L698.2 356.2z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M178.2 313.3L183 314.5L183 303.2L178.2 302.1z" fill="#818a93" stroke="#6b7278" stroke-width="1.3"/><path d="M183 314.5L255.8 263.2L255.8 251.9L183 303.2z" fill="#717a82" stroke="#6b7278" stroke-width="1.3"/><path d="M178.2 302.1L183 303.2L255.8 251.9L251 250.8z" fill="#8b959f" stroke="#6b7278" stroke-width="1.3"/><path d="M197 298.5L177.4 279.6" fill="none" stroke="#59636d" stroke-width="6"/><circle cx="197" cy="298.5" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="177.4" cy="279.6" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M225 278.8L205.4 259.8" fill="none" stroke="#59636d" stroke-width="6"/><circle cx="225" cy="278.8" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="205.4" cy="259.8" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M233.2 266.9L236.4 275.6L227.6 268.4L230.8 277.2L222 270L225.2 278.8L216.4 271.5L219.6 280.3L210.8 273.1L214 281.9L205.2 274.7L208.4 283.4L199.6 276.2" fill="none" stroke="#59636d" stroke-width="1.6"/><path d="M562.3 403.5L567.1 404.7L567.1 393.4L562.3 392.3z" fill="#818a93" stroke="#6b7278" stroke-width="1.3"/><path d="M567.1 404.7L639.9 353.4L639.9 342.1L567.1 393.4z" fill="#717a82" stroke="#6b7278" stroke-width="1.3"/><path d="M562.3 392.3L567.1 393.4L639.9 342.1L635.1 341z" fill="#8b959f" stroke="#6b7278" stroke-width="1.3"/><path d="M581.1 388.7L561.5 369.8" fill="none" stroke="#59636d" stroke-width="6"/><circle cx="581.1" cy="388.7" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="561.5" cy="369.8" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M609.1 369L589.5 350" fill="none" stroke="#59636d" stroke-width="6"/><circle cx="609.1" cy="369" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="589.5" cy="350" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><path d="M617.3 357.1L620.5 365.8L611.7 358.6L614.9 367.4L606.1 360.2L609.3 369L600.5 361.7L603.7 370.5L594.9 363.3L598.1 372.1L589.3 364.9L592.5 373.6L583.7 366.4" fill="none" stroke="#59636d" stroke-width="1.6"/><path d="M580.5 421.8L588.3 423.6L588.3 377.6L580.5 375.7z" fill="#ac997a" stroke="#6b7278" stroke-width="1.3"/><path d="M588.3 423.6L682.4 357.3L682.4 311.3L588.3 377.6z" fill="#97876c" stroke="#6b7278" stroke-width="1.3"/><path d="M580.5 375.7L588.3 377.6L682.4 311.3L674.6 309.5z" fill="#b9a584" stroke="#6b7278" stroke-width="1.3"/><path d="M165 333.7L560.7 426.6L560.7 380.6L165 287.6z" fill="#ac997a" stroke="#6b7278" stroke-width="1.2" stroke-dasharray="6 4" fill-opacity="0.35"/><path d="M560.7 426.6L565.2 423.4L565.2 377.4L560.7 380.6z" fill="#97876c" stroke="#6b7278" stroke-width="1.2" stroke-dasharray="6 4" fill-opacity="0.35"/><path d="M165 287.6L560.7 380.6L565.2 377.4L169.5 284.5z" fill="#b9a584" stroke="#6b7278" stroke-width="1.2" stroke-dasharray="6 4" fill-opacity="0.35"/><path d="M135.3 336L160.5 341.9L160.5 290.8L135.3 284.9z" fill="#c8beab" stroke="#6b7278" stroke-width="1.3"/><path d="M160.5 341.9L175.1 331.7L175.1 280.5L160.5 290.8z" fill="#b1a896" stroke="#6b7278" stroke-width="1.3"/><path d="M135.3 284.9L160.5 290.8L175.1 280.5L149.9 274.6z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M141.7 333.8L146.2 344.1L141.2 349.2L145.7 356.4L141.7 374.8L147.3 415.7L144 423.9L146.2 436.2L164.1 436.2L166.4 423.9L163 415.7L168.6 374.8L164.7 356.4L169.2 349.2L164.1 344.1L168.6 333.8z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M556.3 434.9L581.5 440.8L581.5 389.6L556.3 383.7z" fill="#c8beab" stroke="#6b7278" stroke-width="1.3"/><path d="M581.5 440.8L596 430.5L596 379.4L581.5 389.6z" fill="#b1a896" stroke="#6b7278" stroke-width="1.3"/><path d="M556.3 383.7L581.5 389.6L596 379.4L570.8 373.5z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M562.7 432.7L567.2 442.9L562.1 448L566.6 455.2L562.7 473.6L568.3 514.6L564.9 522.7L567.2 535L585.1 535L587.3 522.7L584 514.6L589.6 473.6L585.7 455.2L590.1 448L585.1 442.9L589.6 432.7z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M194.3 225.1L679.3 339L679.3 328.7L194.3 214.8z" fill="#c8beab" stroke="#6b7278" stroke-width="1.3"/><path d="M679.3 339L735.3 299.5L735.3 289.3L679.3 328.7z" fill="#b1a896" stroke="#6b7278" stroke-width="1.3"/><path d="M194.3 214.8L679.3 328.7L735.3 289.3L250.3 175.4z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><path d="M104.7 288.2L589.7 402.1L589.7 391.8L104.7 278z" fill="#83acdb" stroke="#1f6fd0" stroke-width="2.2" fill-opacity="0.38"/><path d="M589.7 402.1L678.2 339.7L678.2 329.5L589.7 391.8z" fill="#7397c1" stroke="#1f6fd0" stroke-width="2.2" fill-opacity="0.38"/><path d="M104.7 278L589.7 391.8L678.2 329.5L193.2 215.6z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2.2" fill-opacity="0.38"/></svg>
--- a/weight.svg
+++ b/weight.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 250 62" width="250" height="62" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="250" height="62" fill="#ffffff"/><rect x="12" y="26" width="226" height="12" rx="3" fill="#ffe2a8" stroke="#b8892b" stroke-width="1"/><rect x="106.2" y="26" width="75.3" height="12" rx="0" fill="#9fdcae" stroke="#2b8a3e" stroke-width="1.2"/><text x="106.2" y="55" fill="#222" font-size="12" text-anchor="middle">14</text><text x="181.5" y="55" fill="#222" font-size="12" text-anchor="middle">22</text><path d="M70.4 20L70.4 42" fill="none" stroke="#222" stroke-width="2.4"/><path d="M64.4 12L76.4 12L70.4 21z" fill="#222"/><text x="70.4" y="55" fill="#222" font-size="12" text-anchor="middle" font-weight="600">10.2</text><text x="238" y="16" fill="#4a5157" font-size="12" text-anchor="end">lb</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 250 36" width="250" height="36"><rect width="250" height="36" fill="#ffffff"/><rect x="0.5" y="12" width="60.5" height="21" fill="#f4b3ac"/><rect x="61.0" y="12" width="61.0" height="21" fill="#ffe0a3"/><rect x="122.0" y="12" width="69.7" height="21" fill="#9fdcae"/><rect x="191.6" y="12" width="57.9" height="21" fill="#f4b3ac"/><path d="M122.0 12L122.0 33M191.6 12L191.6 33" stroke="#111" stroke-width="1.2"/><rect x="0.5" y="12" width="249" height="21" fill="none" stroke="#9aa1a8"/><path d="M88.9 10L88.9 33" stroke="#111" stroke-width="2.6"/><path d="M82.9 1L94.9 1L88.9 11z" fill="#111"/></svg>
\ No newline at end of file
```
