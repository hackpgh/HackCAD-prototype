---
id: SCR-ASM-04.CR-2
target: SCR-ASM-04
kind: correction
version: pending
date: 2026-12-31
issue: "#105"
summary: "As built (#105): the conflict card stands in the view and names what each choice removes; the marks in the view and what a click picks are described; constraints are not steps of the History; the mockup shows the panel as built, with Show all, nothing selected and a lost opening"
pins: [definition@0.12.4]
from: a598682aeed5
to: 388543113cfa
---

## Clauses

@ E1 edit
~ Constraint buttons | selection | [-Centre-]{+"Centre+} [-on,-]{+on",+} [-Concentric,-]{+"Concentric",+} [-Distance,-]{+"Distance",+} [-Align,-]{+"Align",+} [-Equal-]{+"Equal+} [-spacing,-]{+spacing",+} [-Symmetric,-]{+"Symmetric",+} [-Angle-]{+"Angle"+} and [-Lock-]{+"Lock+} [-position;-]{+position";+} those that do not fit the selection are hidden, and [-Show-]{+"Show+} [-all-]{+all"+} reveals them with what to [-select-]{+select; while a constraint is made or changed, only its own button is shown+}
@ E2 replace
- Value | constraint | Number field that accepts parameters, for Distance, Equal spacing and Angle
+ Value | constraint | Number field that accepts parameters, for "Distance", "Equal spacing" and "Angle"; "Straight", "Across" and "Up and down" choose how a distance is measured, "Level" and "One above the other" how parts are aligned
@ E3 edit
~ Constraint list | part | In words: "Display is centred on Screen window", each with [-Edit,-]{+"Edit",+} [-Turn-]{+"Turn off" and "Delete"; one that is+} off {+says so +}and [-Delete-]{+has "Turn on"+}
@ E4 edit
~ State | solver | [-"Placed",-]{+"✓ Placed",+} "Partly placed: can slide left and right" or "Free"
@ E5 replace
- Conflict card | solver | The same card as in sketches, naming the constraints involved
+ Conflict card | solver | The same card as in sketches, in the view beside the part, naming the constraints involved and saying what each choice removes: "Keep 12 · removes: …", "Remove another rule instead", "Keep 10 mm", "Show (10 mm), don't enforce it"
@ E6 insert after E5
+ Marks in the view | all parts of the open assembly | While the panel is open, or when the assembly has a positioning constraint: a free part is drawn faint and dashed with the tag "free", a partly placed one has a blue arrow for each way it can still go, and a placed one is drawn plainly; the tree says "Pi Zero · free"
@ S2 edit
~ state lost reference: [-the-]{+what+} [-opening-]{+a constraint holds to+} no longer exists → the constraint turns red with [-Pick-]{+"Pick+} [-again;-]{+again";+} the part stays where it was
@ I1 edit
~ entry: [-Position-]{+"Position"+} in the toolbar, or a part's right-click menu
@ I2 insert after I1
+ The part that is picked first is the one that moves; the first click on it picks the whole part, another click on the same face picks that face, and an edge or a hole picks itself
@ I3 insert after I2
+ Enter adds the constraint and Escape goes back one step; a drag moves the part only in the ways that are still free

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -3,3 +3,3 @@
 import "hackcad/motion"
-@Screen(title: "retro handheld — HackCAD", id: "SCR-ASM-04", device: .wide)
+@Screen(title: "retro handheld — HackCAD", id: "SCR-ASM-04", device: .fit, chrome: "none")
 
@@ -16,50 +16,96 @@
 
-AppWindow(tab: "Assembly", type: "Electronics", units: "mm · 0.01", selected: "Display", hint: "Type the distance, then press Enter") tools: {
-  AssemblyTools(on: "Position")
-} left: {
-  Label("Assembly tree")
-  TreeWidget {
-    TreeWidgetItem("Front shell") { ProcessChip(process: "print") }
-    TreeWidgetItem("Display") { ProcessChip(process: "bought", on: true) }.selected()
-    TreeWidgetItem("D-pad") { ProcessChip(process: "print") }
-    TreeWidgetItem("Button cap × 4") { ProcessChip(process: "print") }
-    TreeWidgetItem("Pi Zero · free") { ProcessChip(process: "bought") }
-    TreeWidgetItem("LiPo · free") { ProcessChip(process: "bought") }
+// One thing that was picked, with the cross that takes it away.
+struct Pick: View {
+  var name: String
+  var body: some View {
+    HStack(spacing: 4) { Text(name); Spacer(); Text("×") }
   }
-  .frame(maxHeight: .infinity)
-} viewport: {
-  ZStack(alignment: .bottomTrailing) {
-    Viewport(picture: "SCR-ASM-04/viewport.svg")
-    HStack { Text("6 placed · 2 free").bold().padding(8).background(.surface).border(.separator).cornerRadius(4) }.padding(12)
+}
+
+VStack(alignment: .leading, spacing: 14) {
+  Titled(title: "retro handheld") {
+    AppWindow(tab: "Assembly", type: "Electronics", units: "mm · 0.01", selected: "Display", hint: "Choose which constraint stays · Esc goes back") tools: {
+      AssemblyTools(on: "Position")
+    } left: {
+      Label("Assembly tree")
+      TreeWidget {
+        TreeWidgetItem("Front shell") { ProcessChip(process: "print") }
+        TreeWidgetItem("Display") { ProcessChip(process: "bought", on: true) }.selected()
+        TreeWidgetItem("D-pad") { ProcessChip(process: "print") }
+        TreeWidgetItem("Button cap × 4") { ProcessChip(process: "print") }
+        TreeWidgetItem("Pi Zero · free") { ProcessChip(process: "bought") }
+        TreeWidgetItem("LiPo · free") { ProcessChip(process: "bought") }
+      }
+      .frame(maxHeight: .infinity)
+    } viewport: {
+      ZStack(alignment: .bottomTrailing) {
+        ZStack(alignment: .topLeading) {
+          ZStack { Viewport(picture: "SCR-ASM-04/viewport.svg") }.id("E6")
+          HStack(alignment: .top, spacing: 6) {
+            Callout(5)
+            VStack(alignment: .leading, spacing: 7) {
+              Text("These rules disagree").bold().foregroundStyle(.red)
+              Text("“Display is 12 mm from the left edge of Front shell” and “Display is centred on Screen window” contradict each other, so nothing was moved.")
+              PushButton("Keep 12 · removes: Display is centred on Screen window")
+              PushButton("Remove another rule instead")
+              PushButton("Keep 10 mm")
+              PushButton("Show (10 mm), don't enforce it")
+            }
+            .padding(8).frame(width: 370, alignment: .leading).background(.surface).border(.red, width: 2).cornerRadius(4).id("E5")
+          }
+          .padding(.leading, 410).padding(.top, 12)
+        }
+        HStack(spacing: 6) { Callout(6); Text("6 placed · 1 partly placed · 2 free").bold().padding(8).background(.surface).border(.separator).cornerRadius(4) }.padding(12)
+      }
+    } right: {
+      VBoxLayout(alignment: .leading, spacing: 10) {
+        HStack(spacing: 8) { Text("Position · Display").bold(); Callout(1) }
+        VStack(spacing: 4) { Pick(name: "the left edge of Display"); Pick(name: "the left edge of Front shell") }
+        HStack(spacing: 5) { PushButton("Distance", checked: true) }.id("E1")
+        VStack(alignment: .leading, spacing: 6) {
+          HStack(spacing: 5) { PushButton("Straight", checked: true); PushButton("Across"); PushButton("Up and down") }
+          HStack(spacing: 8) { Label("Distance"); LineEdit("12").state(.focused).frame(width: 110); Callout(2) }
+        }
+        .id("E2")
+        HStack(spacing: 8) { Text("Constraints").bold(); Callout(3) }
+        VStack(spacing: 6) {
+          ConstraintRow(line: "Display is centred on Screen window")
+          ConstraintRow(line: "Display is 10 mm from the left edge of Front shell")
+        }
+        .id("E3")
+        HStack(spacing: 8) { Text("✓ Placed").bold().foregroundStyle(.green).id("E4"); Callout(4) }
+        Spacer()
+        HStack { Spacer(); PushButton("Cancel"); PushButton("Change") }
+      }
+      .padding(6).frame(maxHeight: .infinity)
+    } history: {
+      Step(label: "Front shell"); Step(label: "Sketch 1"); Step(label: "Screen window"); RollbackBar()
+    }
   }
-} right: {
-  VBoxLayout(alignment: .leading, spacing: 10) {
-    HStack(spacing: 8) { Text("Position · Display").bold(); Callout(1) }
-    VStack(alignment: .leading, spacing: 5) {
-      HStack(spacing: 5) { PushButton("Centre on"); PushButton("Distance", checked: true); PushButton("Align") }
-      HStack(spacing: 5) { PushButton("Symmetric"); PushButton("Angle"); PushButton("Lock position") }
-      Link("Show all", destination: "#")
+  HStack(alignment: .top, spacing: 14) {
+    OtherState(when: "Nothing selected", width: 290) {
+      Text("Position").bold()
+      Text("Select a part to position").foregroundStyle(.secondary)
     }
-    .id("E1")
-    HStack(spacing: 8) { Label("Distance:"); LineEdit("10 mm").state(.focused).frame(width: 110).id("E2"); Callout(2) }
-    VStack(alignment: .leading, spacing: 7) {
-      HStack(spacing: 8) { Text("⚠ These rules disagree").bold().foregroundStyle(.red); Callout(5) }
-      Text("Distance to the case edge is 10, but Display is centred on Screen window, which puts it at 12")
-      PushButton("Keep 10 · removes: centred")
-      PushButton("Keep 12")
-      PushButton("Show (12), don't enforce it")
+    OtherState(when: "One part selected, with Show all", width: 420) {
+      Text("Position · Display").bold()
+      Pick(name: "Display")
+      HStack(spacing: 5) { PushButton("Centre on").disabled(); PushButton("Concentric").disabled(); PushButton("Distance").disabled(); PushButton("Align").disabled() }
+      HStack(spacing: 5) { PushButton("Equal spacing").disabled(); PushButton("Symmetric").disabled(); PushButton("Angle").disabled() }
+      HStack(spacing: 5) { PushButton("Lock position"); PushButton("Show all", checked: true) }
+      Text("Centre on: select the part, then the part, face or opening to put it in the middle of").foregroundStyle(.secondary)
+      Text("Concentric: select something round on the part, then something round on another one").foregroundStyle(.secondary)
+      Text("Distance: select the part or an edge of it, then the part, face or edge to measure from").foregroundStyle(.secondary)
+      Text("… one line for each of the others").foregroundStyle(.secondary)
     }
-    .padding(8).frame(maxWidth: .infinity, alignment: .leading).border(.red, width: 2).cornerRadius(4).id("E5")
-    HStack(spacing: 8) { Text("Constraints").bold(); Callout(3) }
-    VStack(spacing: 6) {
-      ConstraintRow(line: "Display is centred on Screen window")
+    OtherState(when: "The opening is gone", width: 420) {
+      VStack(alignment: .leading, spacing: 4) {
+        Text("Display is centred on Screen window").foregroundStyle(.red)
+        Text("Screen window is no longer there, so this holds the place where it was. Pick it again.").foregroundStyle(.red)
+        HStack(spacing: 4) { PushButton("Pick again"); PushButton("Turn off"); PushButton("Delete") }
+      }
+      .padding(6).background(.surface).border(.red).cornerRadius(3)
     }
-    .id("E3")
-    HStack(spacing: 8) { Text("✓ Placed").bold().foregroundStyle(.green).id("E4"); Callout(4) }
-    Spacer()
-    PanelEnd(ready: false)
   }
-  .padding(6).frame(maxHeight: .infinity)
-} history: {
-  Step(label: "Front shell"); Step(label: "Display"); Step(label: "D-pad"); Step(label: "Buttons"); Step(label: "Centre on: Display"); Step(label: "Distance · preview", state: "active"); RollbackBar()
 }
+.padding(4)
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Positions whole parts with the words members know from sketches.
+
+The panel is open in the properties while the view and the tree stay in use. A constraint is not a step of the History: it is made, changed and deleted in the list of the panel, and each of these is one step of undo. While a constraint is made the parts stand in the view as they would stand with it.
--- a/viewport.svg
+++ b/viewport.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><rect x="110" y="170" width="665" height="294" rx="60" fill="#eceae4" stroke="#6b7278" stroke-width="2"/><rect x="124" y="184" width="637" height="266" rx="48" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.2"/><rect x="285" y="201.5" width="315" height="231" rx="4" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><text x="442.5" y="447.5" fill="#4a5157" font-size="12" text-anchor="middle">Screen window</text><rect x="295.5" y="212" width="294" height="210" rx="2" fill="#dbe9fa" stroke="#1f6fd0" stroke-width="3"/><text x="442.5" y="345" fill="#222" font-size="14" text-anchor="middle" font-weight="600">Display</text><path d="M430.5 317L454.5 317" fill="none" stroke="#c92a2a" stroke-width="2"/><path d="M442.5 305L442.5 329" fill="none" stroke="#c92a2a" stroke-width="2"/><path d="M470.5 304L481.5 323.8H459.5z" fill="#c92a2a" stroke="#fff" stroke-width="1.5"/><path d="M470.5 311.1v6.1M470.5 319.9v1.6" stroke="#fff" stroke-width="2"/><path d="M187 247L215 247L215 275L243 275L243 303L215 303L215 331L187 331L187 303L159 303L159 275L187 275z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3"/><text x="201" y="355.5" fill="#222" font-size="12.5" text-anchor="middle">D-pad</text><circle cx="680.5" cy="222.5" r="15.4" fill="#d4d9de" stroke="#6b7278" stroke-width="1.4"/><text x="680.5" y="227" fill="#222" font-size="12.5" text-anchor="middle">X</text><path d="M698 222.5L733 222.5" fill="none" stroke="#9aa1a8" stroke-width="1"/><circle cx="680.5" cy="269.8" r="15.4" fill="#d4d9de" stroke="#6b7278" stroke-width="1.4"/><text x="680.5" y="274.2" fill="#222" font-size="12.5" text-anchor="middle">Y</text><path d="M726 224.5L726 267.8" fill="none" stroke="#444" stroke-width="1.1"/><path d="M726 270.8L730.5 260.7L721.5 260.7z" fill="#444"/><path d="M726 221.5L721.5 231.5L730.5 231.5z" fill="#444"/><rect x="706.4" y="235.6" width="37.3" height="22" rx="3" fill="#fff" stroke="none"/><text x="725" y="250.6" fill="#222" font-size="12" text-anchor="middle">13.5</text><path d="M698 269.8L733 269.8" fill="none" stroke="#9aa1a8" stroke-width="1"/><circle cx="680.5" cy="317" r="15.4" fill="#d4d9de" stroke="#6b7278" stroke-width="1.4"/><text x="680.5" y="321.5" fill="#222" font-size="12.5" text-anchor="middle">A</text><path d="M726 271.8L726 315" fill="none" stroke="#444" stroke-width="1.1"/><path d="M726 318L730.5 308L721.5 308z" fill="#444"/><path d="M726 268.8L721.5 278.8L730.5 278.8z" fill="#444"/><rect x="706.4" y="282.9" width="37.3" height="22" rx="3" fill="#fff" stroke="none"/><text x="725" y="297.9" fill="#222" font-size="12" text-anchor="middle">13.5</text><path d="M698 317L733 317" fill="none" stroke="#9aa1a8" stroke-width="1"/><circle cx="680.5" cy="364.2" r="15.4" fill="#d4d9de" stroke="#6b7278" stroke-width="1.4"/><text x="680.5" y="368.8" fill="#222" font-size="12.5" text-anchor="middle">B</text><path d="M726 319L726 362.2" fill="none" stroke="#444" stroke-width="1.1"/><path d="M726 365.2L730.5 355.2L721.5 355.2z" fill="#444"/><path d="M726 316L721.5 326L730.5 326z" fill="#444"/><rect x="706.4" y="330.1" width="37.3" height="22" rx="3" fill="#fff" stroke="none"/><text x="725" y="345.1" fill="#222" font-size="12" text-anchor="middle">13.5</text><path d="M698 364.2L733 364.2" fill="none" stroke="#9aa1a8" stroke-width="1"/><path d="M372.5 170L372.5 136" fill="none" stroke="none" stroke-width="1"/><path d="M355 172L355 210" fill="none" stroke="#c92a2a" stroke-width="1.6"/><path d="M355 213L359.5 203L350.5 203z" fill="#c92a2a"/><path d="M355 169L350.5 179L359.5 179z" fill="#c92a2a"/><path d="M355 191L313 114" fill="none" stroke="#c92a2a" stroke-width="1.2"/><rect x="290.2" y="91" width="45.5" height="23" rx="3" fill="#fff" stroke="#c92a2a"/><text x="313" y="107" fill="#222" font-size="13" text-anchor="middle">10 mm</text><path d="M269 91L280 110.8H258z" fill="#c92a2a" stroke="#fff" stroke-width="1.5"/><path d="M269 98.2v6.1M269 107v1.6" stroke="#fff" stroke-width="2"/><rect x="187" y="506" width="227.5" height="105" rx="3" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><text x="300.8" y="548" fill="#222" font-size="13" text-anchor="middle">Pi Zero</text><rect x="281.6" y="571" width="38.2" height="22.5" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="300.8" y="586.5" fill="#1f6fd0" font-size="12.5" text-anchor="middle">free</text><rect x="502" y="506" width="210" height="105" rx="3" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><text x="607" y="548" fill="#222" font-size="13" text-anchor="middle">LiPo</text><rect x="587.9" y="571" width="38.2" height="22.5" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="607" y="586.5" fill="#1f6fd0" font-size="12.5" text-anchor="middle">free</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="904" height="682" fill="#f7f8fa"/><rect x="110" y="170" width="665" height="294" rx="60" fill="#eceae4" stroke="#6b7278" stroke-width="2"/><rect x="124" y="184" width="637" height="266" rx="48" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.2"/><rect x="285" y="201.5" width="315" height="231" rx="4" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><text x="442.5" y="447.5" fill="#4a5157" font-size="12" text-anchor="middle">Screen window</text><rect x="295.5" y="212" width="294" height="210" rx="2" fill="#dbe9fa" stroke="#1f6fd0" stroke-width="3"/><text x="442.5" y="345" fill="#222" font-size="14" text-anchor="middle" font-weight="600">Display</text><path d="M187 247L215 247L215 275L243 275L243 303L215 303L215 331L187 331L187 303L159 303L159 275L187 275z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3"/><text x="201" y="386" fill="#222" font-size="12.5" text-anchor="middle">D-pad</text><circle cx="680.5" cy="222.5" r="15.4" fill="#d4d9de" stroke="#6b7278" stroke-width="1.4"/><text x="680.5" y="227" fill="#222" font-size="12.5" text-anchor="middle">X</text><circle cx="680.5" cy="269.8" r="15.4" fill="#d4d9de" stroke="#6b7278" stroke-width="1.4"/><text x="680.5" y="274.2" fill="#222" font-size="12.5" text-anchor="middle">Y</text><circle cx="680.5" cy="317" r="15.4" fill="#d4d9de" stroke="#6b7278" stroke-width="1.4"/><text x="680.5" y="321.5" fill="#222" font-size="12.5" text-anchor="middle">A</text><circle cx="680.5" cy="364.2" r="15.4" fill="#d4d9de" stroke="#6b7278" stroke-width="1.4"/><text x="680.5" y="368.8" fill="#222" font-size="12.5" text-anchor="middle">B</text><rect x="187" y="506" width="227.5" height="105" rx="3" fill="#d4d9de" fill-opacity="0.35" stroke="#222" stroke-width="1.4" stroke-dasharray="7 4"/><text x="300.8" y="548" fill="#222" font-size="13" text-anchor="middle">Pi Zero</text><rect x="281.6" y="571" width="38.2" height="22.5" rx="3" fill="#fff" stroke="#9aa1a8"/><text x="300.8" y="586.5" fill="#222" font-size="12.5" text-anchor="middle">free</text><rect x="502" y="506" width="210" height="105" rx="3" fill="#d4d9de" fill-opacity="0.35" stroke="#222" stroke-width="1.4" stroke-dasharray="7 4"/><text x="607" y="548" fill="#222" font-size="13" text-anchor="middle">LiPo</text><rect x="587.9" y="571" width="38.2" height="22.5" rx="3" fill="#fff" stroke="#9aa1a8"/><text x="607" y="586.5" fill="#222" font-size="12.5" text-anchor="middle">free</text><path d="M201 212L201 366M194 222L201 212L208 222M194 356L201 366L208 356" fill="none" stroke="#1f6fd0" stroke-width="2.4"/><path d="M253 289A52 52 0 1 1 238 252.2M227 251L238 252.2L240 241" fill="none" stroke="#1f6fd0" stroke-width="2.4"/></svg>
\ No newline at end of file
```
