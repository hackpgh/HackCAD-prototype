---
id: DLG-ELEC-04.CR-2
target: DLG-ELEC-04
kind: revision
version: pending
date: 2027-01-01
issue: "#122"
summary: "As built (#122): caps are typed, openings for ports in the same dialog, what is checked and what is not"
pins: [definition@0.12.4]
from: bbf3f382fe0b
to: 12dd6116afcb
---

## Clauses

@ E1 replace
- From board | the controls under the picked shell | a list: D-pad, A, B, X, Y, Start, Select, stick
+ Controls of the board | the buttons, switches and sticks on the board | a list with a tick for each opening, in the order of the parts; "One cap for the whole D-pad" makes one row of the four
@ E2 edit
~ Clearance |{+ "Clearance:+} cap size [-+ 0.4 mm-]{++"+} | a value [-field;-]{+field, 0.4 mm by default, over the full width of the cap;+} changes the preview [-live-]{+and the section at once+}
@ E3 edit
~ Chamfer | [-0.6 mm-]{+"Chamfer:"+} | a value [-field-]{+field, 0.6 mm by default; 0 for none+}
@ E4 edit
~ Stack-up section | the control picked in E1 | switch, cap and opening in section, with their [-sizes-]{+sizes,+} and [-"Cap-]{+how far the cap+} stands[- 1.2 mm-] above the [-case"-]{+case+}
@ E5 edit
~ Stick travel | the stick's opening | [-"Full-]{+"✓ Full+} travel" [-with-]{+in+} [-a green tick,-]{+green,+} or the angle at which it touches
@ E7 insert after E6
+ Openings for | "From board" for its controls, "Ports" for its ports; the board, and the part that the openings go into | one board alone is picked already
@ E8 insert after E7
+ Cap | "Round", "Cross" or "Stick", and the sizes of the cap picked in E1 | the library has no caps, so the member types them; "Use this size for all round caps without one" fills the others; neck, cap thickness, pivot height and full tilt for a stick only
@ E9 insert after E8
+ Openings | for ports: one row per port with the size of its opening, and a row for the finger notch under a card socket | as in the enclosure dialog
@ E10 insert after E9
+ What is checked | a text | what was checked against the shell, and what the member has to measure or try
@ S1 edit
~ state no cap size: [-the-]{+nothing typed for a+} control [-has-]{+yet+} [-no-]{+→+} [-cap-]{+its row ends+} in[- the library →-] "Type the cap size." [-on-]{+and+} [-its-]{+it+} [-row-]{+gets no opening+}
@ S4 insert after S3
+ state height not typed: the opening is made, and the section asks for the height of the cap
@ S5 insert after S4
+ state no board: the project has no board with controls or ports → the hint bar says what to place first, and OK is disabled
@ S6 insert after S5
+ state not under the shell, or an opening that reaches over an edge or into another hole: the row says so in amber
@ I1 edit
~ entry: Cutout [-▸-]{+in+} [-From-]{+the+} [-board,-]{+toolbar,+} then [-pick -]a {+click on the board and on the +}shell
@ I2 edit
~ exit: OK adds one Cutout feature that follows the controls{+ or ports; its step opens the same settings+}
@ A2 insert after A1
+ every row can be reached and toggled from the keyboard

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -8,3 +8,3 @@
   Separator()
-  ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Chamfer"); ToolButton("Shell"); ToolButton("Split"); ToolButton("Cutout", checked: true); ToolButton("Boss"); ToolButton("Insert part"); ToolButton("Test fit")
+  ToolButton("Board"); ToolButton("Place part"); ToolButton("Mounting plate"); ToolButton("Route"); ToolButton("Enclosure"); ToolButton("Cutout", checked: true); ToolButton("Design check")
 } left: {
@@ -24,11 +24,29 @@
   VBoxLayout(spacing: 7) {
-    Label("Control openings").bold()
-    HBoxLayout(spacing: 6) { Label("From board · Controller board"); Callout(1) }
-    GridLayout(columns: 2, spacing: 6) {
-      CheckBox("D-pad", checked: true); CheckBox("A", checked: true)
-      CheckBox("B", checked: true); CheckBox("X", checked: true)
-      CheckBox("Y", checked: true); CheckBox("Start", checked: true)
-      CheckBox("Select", checked: true); CheckBox("stick", checked: true)
+    Label("Cutout").bold()
+    HBoxLayout(spacing: 6) { Label("Openings for").bold(); Callout(7) }
+    VBoxLayout(spacing: 5) {
+      ComboBox(items: ["From board", "Ports"], currentText: "From board")
+      ComboBox(items: ["Controller board"], currentText: "Controller board")
+      HBoxLayout(spacing: 6) { Label("Shell"); Label("Front shell"); Spacer() }
     }
-    .padding(7).border(.separator).id("E1")
+    .id("E7")
+    Separator()
+    HBoxLayout(spacing: 6) { Label("Controls of the board").bold(); Callout(1) }
+    VBoxLayout(spacing: 4) {
+      CheckBox("D-pad · opening 26.4 mm", checked: true)
+      CheckBox("A · opening 8.4 mm", checked: true)
+      CheckBox("B · opening 8.4 mm", checked: true)
+      CheckBox("X · opening 8.4 mm", checked: true)
+      CheckBox("Analog stick · Type the cap size.", checked: true)
+      CheckBox("One cap for the whole D-pad", checked: true)
+    }
+    .id("E1")
+    Separator()
+    HBoxLayout(spacing: 6) { Label("Cap").bold(); Callout(8) }
+    VBoxLayout(spacing: 5) {
+      HBoxLayout(spacing: 6) { Label("Cap").frame(width: 130); ComboBox(items: ["Round", "Cross", "Stick"], currentText: "Round") }
+      HBoxLayout(spacing: 6) { Label("Size").frame(width: 130); LineEdit("8 mm") }
+      HBoxLayout(spacing: 6) { Label("Height").frame(width: 130); LineEdit("7 mm") }
+    }
+    .id("E8")
     Separator()
@@ -39,5 +57,5 @@
     VStack(alignment: .leading, spacing: 5) {
-      Image("DLG-ELEC-04/section.svg").resizable().frame(width: 246, height: 170)
-      Text("Switch 4.3 mm · cap 8.0 mm · opening 8.4 mm").font(.caption)
-      Text("Cap stands 1.2 mm above the case")
+      Image("DLG-ELEC-04/section.svg").resizable().frame(width: 190, height: 131)
+      Text("Switch 5.75 mm · cap 8 mm · opening 8.4 mm").font(.caption)
+      Text("Cap stands 1.15 mm above the case")
     }
@@ -46,2 +64,3 @@
     HBoxLayout(spacing: 6) { Label("Stick travel:"); Text("✓ Full travel").foregroundStyle(.green).id("E5"); Callout(5); Spacer() }
+    HBoxLayout(spacing: 6) { VBoxLayout(spacing: 3) { Label("Print one opening first.") }.id("E10"); Callout(10); Spacer() }
     Spacer()
@@ -51,3 +70,3 @@
 } history: {
-  Step(label: "Split: lip"); Step(label: "Display (ref)"); Step(label: "Cutout: window"); Step(label: "Cutout: controls · preview", state: "active")
+  Step(label: "Board"); Step(label: "Front shell"); Step(label: "Back shell"); Step(label: "Cutout 1 · preview", state: "active")
   RollbackBar()
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
-This dialog cuts an opening for every button and stick on a board. A live section shows how the switch, the cap and the opening stack up.
+This dialog cuts an opening for every button and stick on a board, or for every port that meets the picked shell. A live section shows how the switch, the cap and the opening stack up.
+
+A wrong opening is found out after hours of printing, so the dialog says what it has checked and what it has not. The rows for ports (E9) take the place of the controls, the cap, the clearance and the section; they look as in the enclosure dialog (DLG-ELEC-03).
--- a/section.svg
+++ b/section.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 246 170" width="246" height="170" font-family="Helvetica,Arial,sans-serif" font-size="11"><rect width="246" height="170" fill="#f7f8fa"/><rect x="8" y="138" width="230" height="10" fill="#bfe3cb" stroke="#6b7278" stroke-width="1" /><text x="40" y="160" text-anchor="middle" fill="#222" font-size="10" >Board</text><rect x="95" y="112" width="56" height="26" fill="#4a5058" stroke="#222" stroke-width="1" /><rect x="111" y="102" width="24" height="10" fill="#8a9097" stroke="#222" stroke-width="1" /><text x="123" y="129" text-anchor="middle" fill="#fff" font-size="10" >Switch</text><path d="M83 102h80v-20h-14V38q0-5-5-5H102q-5 0-5 5v44H83z" fill="#f1c27a" stroke="#7a5a1e" stroke-width="1.2" /><text x="123" y="72" text-anchor="middle" fill="#222" font-size="10" >Cap</text><path d="M8 58h77v20H8zM8 58h74l3 5" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.1" /><path d="M238 58h-77v20h77z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.1" /><text x="30" y="72" text-anchor="middle" fill="#222" font-size="10" >Shell</text><rect x="85" y="50" width="76" height="34" fill="none" stroke="#1f6fd0" stroke-width="1.4" stroke-dasharray="4 3"/><path d="M97 20L149 20" stroke="#444" stroke-width="1" fill="none" /><path d="M97 15L97 25" stroke="#444" stroke-width="1" fill="none" /><path d="M149 15L149 25" stroke="#444" stroke-width="1" fill="none" /><rect x="97.92" y="8.6" width="50.16" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="123" y="22.4" text-anchor="middle" fill="#222" font-size="12" >8.0 mm</text><path d="M97 20L97 32" stroke="#999" stroke-width="0.7" fill="none" /><path d="M149 20L149 32" stroke="#999" stroke-width="0.7" fill="none" /><path d="M85 84L85 98" stroke="#999" stroke-width="0.7" fill="none" /><path d="M161 84L161 98" stroke="#999" stroke-width="0.7" fill="none" /><rect x="182.51" y="83.55" width="46.98" height="17.6" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="206" y="96.2" text-anchor="middle" fill="#222" font-size="11" >8.4 mm</text><path d="M161 94L180 94" stroke="#444" stroke-width="1" fill="none" /><path d="M149 33L196 33" stroke="#999" stroke-width="0.7" fill="none" /><path d="M190 33L190 58" stroke="#444" stroke-width="1" fill="none" /><rect x="188.51" y="34.55" width="46.98" height="17.6" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="212" y="47.2" text-anchor="middle" fill="#222" font-size="11" >1.2 mm</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 246 170" width="246" height="170" font-family="Helvetica,Arial,sans-serif" font-size="11"><rect width="246" height="170" fill="#f7f8fa"/><rect x="8" y="138" width="230" height="10" fill="#bfe3cb" stroke="#6b7278" stroke-width="1" /><text x="40" y="160" text-anchor="middle" fill="#222" font-size="10" >Board</text><rect x="95" y="112" width="56" height="26" fill="#4a5058" stroke="#222" stroke-width="1" /><rect x="111" y="102" width="24" height="10" fill="#8a9097" stroke="#222" stroke-width="1" /><text x="123" y="129" text-anchor="middle" fill="#fff" font-size="10" >Switch</text><path d="M83 102h80v-20h-14V38q0-5-5-5H102q-5 0-5 5v44H83z" fill="#f1c27a" stroke="#7a5a1e" stroke-width="1.2" /><text x="123" y="72" text-anchor="middle" fill="#222" font-size="10" >Cap</text><path d="M8 58h77v20H8zM8 58h74l3 5" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.1" /><path d="M238 58h-77v20h77z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.1" /><text x="30" y="72" text-anchor="middle" fill="#222" font-size="10" >Shell</text><rect x="85" y="50" width="76" height="34" fill="none" stroke="#1f6fd0" stroke-width="1.4" stroke-dasharray="4 3"/><path d="M97 20L149 20" stroke="#444" stroke-width="1" fill="none" /><path d="M97 15L97 25" stroke="#444" stroke-width="1" fill="none" /><path d="M149 15L149 25" stroke="#444" stroke-width="1" fill="none" /><rect x="97.92" y="8.6" width="50.16" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="123" y="22.4" text-anchor="middle" fill="#222" font-size="12" >8 mm</text><path d="M97 20L97 32" stroke="#999" stroke-width="0.7" fill="none" /><path d="M149 20L149 32" stroke="#999" stroke-width="0.7" fill="none" /><path d="M85 84L85 98" stroke="#999" stroke-width="0.7" fill="none" /><path d="M161 84L161 98" stroke="#999" stroke-width="0.7" fill="none" /><rect x="182.51" y="83.55" width="46.98" height="17.6" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="206" y="96.2" text-anchor="middle" fill="#222" font-size="11" >8.4 mm</text><path d="M161 94L180 94" stroke="#444" stroke-width="1" fill="none" /><path d="M149 33L196 33" stroke="#999" stroke-width="0.7" fill="none" /><path d="M190 33L190 58" stroke="#444" stroke-width="1" fill="none" /><rect x="188.51" y="34.55" width="46.98" height="17.6" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="212" y="47.2" text-anchor="middle" fill="#222" font-size="11" >1.15 mm</text></svg>
\ No newline at end of file
```
