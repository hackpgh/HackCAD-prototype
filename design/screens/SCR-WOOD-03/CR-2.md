---
id: SCR-WOOD-03.CR-2
target: SCR-WOOD-03
kind: revision
version: pending
date: 2026-12-26
issue: "#76"
summary: "as built (#76): joinery"
pins: [definition@0.12.1]
from: 9d0f1939db94
to: c18aeff75f79
---

## Clauses

@ E2 edit
~ Parts | the selection | "Side gets the groove · Shelf goes in", with [-"Swap"-]{+the button "Swap", which is grey with the reason where the parts cannot be exchanged, and a cross to pick other parts+}
@ E3 edit
~ Sizes | defaults from the parts' thickness | the fields of the chosen type, such as "Tenon [-thickness-]{+thickness"+} [-1/4",-]{+1/4+} [-"Length-]{+in,+} [-1",-]{+"Length" 1 in,+} "Shoulders all round"{+ 1/4 in and "Gap for glue"; the main sizes also stand beside the joint in the view+}
@ E4 edit
~ Apply to all | similar pairs found | "Apply to all [-4-]{+8+} [-aprons"-]{+places like this"+}
@ E5 replace
- Result line | after OK | "8 joints · 4 parts got longer", and the parts are highlighted
+ Result line | after OK, until the next action | "✓ 8 joints · 4 parts got longer" in the properties, or at the bottom of the view when those are folded away; the parts are highlighted, each with its note, such as "+1 in tenon, 2 ends"
@ S2 edit
~ state cannot join: the parts do not [-meet,-]{+meet+} [-or-]{+→ both are outlined in amber and+} the{+ panel says how far apart they are, "The parts don't meet: they are 3/4 in apart"; a+} type does not suit them → [-the type-]{+it+} is grey with the reason, "A box joint needs two parts that meet at a corner"
@ I4 edit
~ [-Enter-]{+Enter, in the panel or in the view,+} commits both parts in one step; one Undo removes the [-joint-]{+joint, or all that were made together+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(selected: "2 parts selected", hint: "Exploded slightly so you can see the tenon") tools: {
+AppWindow(selected: "2 parts selected", hint: "Pick another joint or type the sizes · Enter makes the joint") tools: {
   WoodTools(active: "Joinery")
@@ -12,5 +12,6 @@
       TreeWidget {
-        TreeWidgetItem("Leg × 4") { WoodChip(process: "cut", on: true) }.selected()
-        TreeWidgetItem("Long apron × 2") { WoodChip(process: "cut", on: true) }.selected()
-        TreeWidgetItem("Short apron × 2") { WoodChip(process: "cut") }
+        TreeWidgetItem("Leg 1") { WoodChip(process: "cut", on: true) }.selected()
+        TreeWidgetItem("Leg 2") { WoodChip(process: "cut") }
+        TreeWidgetItem("Apron, front") { WoodChip(process: "cut", on: true) }.selected()
+        TreeWidgetItem("Apron, back") { WoodChip(process: "cut") }
       }
@@ -34,11 +35,12 @@
     HStack(spacing: 8) { Text("Parts").bold(); Callout(2) }
-    HStack(spacing: 8) { Text("Leg gets the mortise · Apron goes in"); Spacer(); PushButton("Swap") }.id("E2")
+    VStack(alignment: .leading, spacing: 6) { Text("Leg 1 gets the mortise · Apron, front goes in"); HStack(spacing: 8) { PushButton("Swap").disabled(); Text("×") } }.id("E2")
     HStack(spacing: 8) { Text("Sizes").bold(); Callout(3) }
     FormLayout {
-      FormRow("Tenon thickness:") { LineEdit("1/4").state(.focused) }
-      FormRow("Length:") { LineEdit("1") }
-      FormRow("Shoulders:") { ComboBox(items: ["all round"], currentText: "all round") }
+      FormRow("Tenon thickness") { LineEdit("1/4 in").state(.focused) }
+      FormRow("Length") { LineEdit("1 in") }
+      FormRow("Shoulders all round") { LineEdit("1/4 in") }
+      FormRow("Gap for glue") { LineEdit("0 in") }
     }
     .id("E3")
-    HStack(spacing: 8) { CheckBox("Apply to all 4 aprons", checked: true).id("E4"); Callout(4) }
+    HStack(spacing: 8) { CheckBox("Apply to all 8 places like this", checked: true).id("E4"); Callout(4) }
     HStack(spacing: 8) { Text("✓ 8 joints · 4 parts got longer").foregroundStyle(.green).id("E5"); Callout(5) }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 One tool for six joints. Both parts change in the preview, because that is the thing to understand.
+
+**As built (#76).** The panel works like those of the other tools: its heading, its fields and "OK" are where they are elsewhere, and the "Joinery" button stands with the model's tools. The view does not pull the parts apart: they are drawn where they are, and the parts of the joint that the wood hides are drawn over them. The result line (E5) appears after OK, when the panel has closed; the mockup shows it below the panel only to give it a place. The state S3 and "Fix fit" (I5) come with F-WOOD-8.
--- a/viewport.svg
+++ b/viewport.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M168.8 346.2L178 373.8L167.5 393.8L178 416.2L184.1 466.2L172.4 516.2L174.9 606.2A55.1 31.8 0 0 0 285.1 606.2L285.1 606.2L287.6 516.2L275.9 466.2L282 416.2L292.5 393.8L282 373.8L291.2 346.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3"/><path d="M168.8 346.2A61.2 35.4 0 0 0 291.2 346.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M178 373.8A52 30.1 0 0 0 282 373.8" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M167.5 393.8A62.5 36.1 0 0 0 292.5 393.8" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M178 416.2A52 30.1 0 0 0 282 416.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M184.1 466.2A45.9 26.5 0 0 0 275.9 466.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M172.4 516.2A57.6 33.2 0 0 0 287.6 516.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M230 40L327.4 96.2L230 152.5L132.6 96.2z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M132.6 346.2L230 402.5L230 152.5L132.6 96.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M327.4 346.2L230 402.5L230 152.5L327.4 96.2z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M284.1 316.2L273.3 322.5L273.3 182.5L284.1 176.2z" fill="#4b3d2c" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 2"/><path d="M278.9 319.2L361.2 366.8" fill="none" stroke="#1f6fd0" stroke-dasharray="3 4"/><path d="M278.9 179.2L361.2 226.8" fill="none" stroke="#1f6fd0" stroke-dasharray="3 4"/><path d="M366.4 223.8L409.7 248.8L398.9 255L355.6 230z" fill="#1f6fd0" fill-opacity=".35" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 2"/><path d="M355.6 370L398.9 395L398.9 255L355.6 230z" fill="#1f6fd0" fill-opacity=".3" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 2"/><path d="M409.7 388.8L398.9 395L398.9 255L409.7 248.8z" fill="#1f6fd0" fill-opacity=".4" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 2"/><path d="M420.5 212.5L706.3 377.5L673.8 396.2L388 231.2z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M388 431.2L673.8 596.2L673.8 396.2L388 231.2z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M706.3 577.5L673.8 596.2L673.8 396.2L706.3 377.5z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M388 431.2L673.8 596.2L673.8 396.2L388 231.2z" fill="#1f6fd0" fill-opacity=".16" stroke="#1f6fd0" stroke-width="2"/><path d="M420.5 212.5L706.3 377.5L673.8 396.2L388 231.2z" fill="#1f6fd0" fill-opacity=".16" stroke="#1f6fd0" stroke-width="2"/><path d="M401 398.8L517.9 460.2L660.8 551.8" fill="none" stroke="#a5876a"/><path d="M401 353.8L517.9 415.2L660.8 506.8" fill="none" stroke="#a5876a"/><path d="M401 308.8L517.9 370.2L660.8 461.8" fill="none" stroke="#a5876a"/><path d="M401 268.8L517.9 330.2L660.8 421.8" fill="none" stroke="#a5876a"/><path d="M355.6 392L398.9 417" fill="none" stroke="#444"/><path d="M355.6 387L355.6 397" fill="none" stroke="#444"/><path d="M398.9 412L398.9 422" fill="none" stroke="#444"/><rect x="325.6" y="415" width="67.2" height="21" rx="3" fill="#fff" /><text x="359.2" y="430" text-anchor="middle" fill="#222" >Length 1</text><path d="M362.1 223.2L388.1 162.2" fill="none" stroke="#444"/><rect x="330.5" y="141.2" width="143.1" height="21" rx="3" fill="#fff" /><text x="402.1" y="156.2" text-anchor="middle" fill="#222" >Tenon thickness 1/4</text><rect x="163.9" y="237.8" width="32.7" height="21" rx="3" fill="#fff" /><text x="180.2" y="252.8" text-anchor="middle" fill="#222" >Leg</text><rect x="503.4" y="415.2" width="81" height="21" rx="3" fill="#fff" /><text x="543.9" y="430.2" text-anchor="middle" fill="#222" >Long apron</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M168.8 346.2L178 373.8L167.5 393.8L178 416.2L184.1 466.2L172.4 516.2L174.9 606.2A55.1 31.8 0 0 0 285.1 606.2L285.1 606.2L287.6 516.2L275.9 466.2L282 416.2L292.5 393.8L282 373.8L291.2 346.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3"/><path d="M168.8 346.2A61.2 35.4 0 0 0 291.2 346.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M178 373.8A52 30.1 0 0 0 282 373.8" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M167.5 393.8A62.5 36.1 0 0 0 292.5 393.8" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M178 416.2A52 30.1 0 0 0 282 416.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M184.1 466.2A45.9 26.5 0 0 0 275.9 466.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M172.4 516.2A57.6 33.2 0 0 0 287.6 516.2" fill="none" stroke="#8a8073" stroke-width=".9"/><path d="M230 40L327.4 96.2L230 152.5L132.6 96.2z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M132.6 346.2L230 402.5L230 152.5L132.6 96.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M327.4 346.2L230 402.5L230 152.5L327.4 96.2z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><g transform="translate(-125.6 -72.6)"><path d="M366.4 223.8L409.7 248.8L398.9 255L355.6 230z" fill="#1f6fd0" fill-opacity=".35" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 2"/><path d="M355.6 370L398.9 395L398.9 255L355.6 230z" fill="#1f6fd0" fill-opacity=".3" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 2"/><path d="M409.7 388.8L398.9 395L398.9 255L409.7 248.8z" fill="#1f6fd0" fill-opacity=".4" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 2"/><path d="M420.5 212.5L706.3 377.5L673.8 396.2L388 231.2z" fill="#c8ac8b" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M388 431.2L673.8 596.2L673.8 396.2L388 231.2z" fill="#b89a78" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M706.3 577.5L673.8 596.2L673.8 396.2L706.3 377.5z" fill="#a5876a" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M388 431.2L673.8 596.2L673.8 396.2L388 231.2z" fill="#1f6fd0" fill-opacity=".16" stroke="#1f6fd0" stroke-width="2"/><path d="M420.5 212.5L706.3 377.5L673.8 396.2L388 231.2z" fill="#1f6fd0" fill-opacity=".16" stroke="#1f6fd0" stroke-width="2"/><path d="M401 398.8L517.9 460.2L660.8 551.8" fill="none" stroke="#a5876a"/><path d="M401 353.8L517.9 415.2L660.8 506.8" fill="none" stroke="#a5876a"/><path d="M401 308.8L517.9 370.2L660.8 461.8" fill="none" stroke="#a5876a"/><path d="M401 268.8L517.9 330.2L660.8 421.8" fill="none" stroke="#a5876a"/></g><rect x="318" y="238" width="152" height="21" rx="3" fill="#fff" stroke="#9aa3ab"/><text x="394.0" y="253" text-anchor="middle" fill="#222" >Tenon thickness 1/4 in</text><rect x="318" y="264" width="80" height="21" rx="3" fill="#fff" stroke="#9aa3ab"/><text x="358.0" y="279" text-anchor="middle" fill="#222" >Length 1 in</text></svg>
\ No newline at end of file
```
