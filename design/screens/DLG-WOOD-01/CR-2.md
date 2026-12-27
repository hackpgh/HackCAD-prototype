---
id: DLG-WOOD-01.CR-2
target: DLG-WOOD-01
kind: revision
version: pending
date: 2026-12-27
issue: "#77"
summary: "as built (#77): cabinet, drawers and panel from boards"
pins: [definition@0.12.1]
from: d24a61e2be41
to: c3c187e559c8
---

## Clauses

@ E2 edit
~ Joinery and Back | — | "Dado and rabbet"; "1/4 in, in a [-groove"-]{+groove"; the line under them names the sheet, "Made from 3/4 in birch plywood"+}
@ E3 edit
~ Panel list |{+ a part of the cabinet is selected, as+} after OK | "Top", "Bottom", "Left side", "Right side", "Back", each with "Edit joint" and "Edit [-panel"-]{+panel"; under them "Change size" and "Add drawers"+}
@ E4 edit
~ Drawers: Count and Heights | — | a [-number;-]{+number from 1 to 12;+} "Even" or [-"Graduated-]{+"Graduated"+} [-(smallest-]{+as pictures; the tip of "Graduated" says that the smallest is+} on [-top)" as pictures-]{+top+}
@ E5 edit
~ Drawers: Slides |{+ the project's slides and the+} Hardware shelf | [-"Side-]{+"Longest+} [-mount,-]{+that+} [-22-]{+fits: 24 in", then each length, such as "22+} in, 1/2 in gap"
@ E6 edit
~ Drawers: Boxes and Fronts | — | "1/2 [-in plywood,-]{+in,+} rabbet joints"; [-"Overlay 3/8 in"-]{+"Overlay"+} or "Inset" as pictures
@ E7 replace
- Section picture | the opening | drawn in section with each gap labelled, while a choice is hovered
+ Section picture | the opening, seen from above | always drawn, each gap labelled, such as "1/2 in slide gap" and "3/8 in overlay"; it shows the fronts under the pointer, or else the chosen ones
@ S3 edit
~ state slides too long: → "22 in slides need 22 1/2 in inside; this cabinet has 20" and the next shorter slide is offered{+ as a button, "Use 18 in slides"; like every refusal it stands above "OK", outside the part that scrolls+}
@ I1 edit
~ entry: "Cabinet" in the toolbar; click a [-front-]{+cabinet,+} [-opening-]{+or select it,+} ▸ "Drawers"{+ in the toolbar, or "Add drawers" under E3+}
@ I3 edit
~ Edit panel → opens [-that-]{+the+} panel's [-sizes;-]{+sheet, front edge and finished size under the list;+} the cabinet keeps its other panels
@ A1 replace
- pictures have names; the panel list is a normal list
+ pictures have names; the rows of the panel list are reached with Tab, and each button is spoken with the name of its panel

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -3,11 +3,15 @@
 import "hackcad/wood"
-@Screen(title: "Cabinet and Drawers", id: "DLG-WOOD-01", device: .fit, chrome: "windows", window: "dialog")
+@Screen(title: "Cabinet and Drawers: the Properties", id: "DLG-WOOD-01", device: .fit)
 
-// A panel the cabinet made, with its two buttons.
-struct PanelRow: View {
-  var name: String
-  var hovered: Bool = false
+// The Properties of the window while `when` holds.
+struct Side: View {
+  var when: String
+  @ViewBuilder var content: some View
   var body: some View {
-    HStack(spacing: 6) { Text(name).bold(hovered); Spacer(); PushButton("Edit joint"); PushButton("Edit panel") }
-      .padding(5).frame(maxWidth: .infinity)
+    VStack(alignment: .leading, spacing: 6) {
+      Text(when).font(.caption).foregroundStyle(.secondary)
+      Label("Properties")
+      VStack(alignment: .leading, spacing: 10) { content; Spacer() }
+        .padding(8).frame(width: 300, height: 660).background(.background).border(.separator)
+    }
   }
@@ -15,60 +19,76 @@
 
-VBoxLayout(spacing: 14) {
-  HStack(alignment: .top, spacing: 20) {
-    VStack(alignment: .leading, spacing: 10) {
-      Text("Cabinet").font(.headline)
-      HStack(spacing: 8) { Text("Outside size").bold(); Callout(1) }
-      FormLayout {
-        FormRow("Width:") { LineEdit("mill_w + 2*clear"); Label("= 21 in") }
-        FormRow("Depth:") { LineEdit("mill_d + 2*clear + 6"); Label("= 26 in") }
-        FormRow("Height:") { LineEdit("top_h - 3"); Label("= 27 in") }
-      }
-      .id("E1")
-      HStack(spacing: 8) { Text("Joinery and Back").bold(); Callout(2) }
-      FormLayout {
-        FormRow("Joinery:") { ComboBox(items: ["Dado and rabbet"], currentText: "Dado and rabbet") }
-        FormRow("Back:") { ComboBox(items: ["1/4 in, in a groove"], currentText: "1/4 in, in a groove") }
+// A panel of the cabinet with its two buttons.
+struct PanelRow: View {
+  var name: String
+  var body: some View {
+    HStack(spacing: 6) { Text(name); Spacer(); PushButton("Edit joint"); PushButton("Edit panel") }
+      .frame(maxWidth: .infinity)
+  }
+}
+
+HBoxLayout(spacing: 18) {
+  Side(when: "The tool Cabinet") {
+    Text("Cabinet").font(.headline)
+    HStack(spacing: 8) { Text("Outside size").bold(); Callout(1) }
+    FormLayout {
+      FormRow("Width") { LineEdit("21 in").state(.focused) }
+      FormRow("Depth") { LineEdit("26 in") }
+      FormRow("Height") { LineEdit("27 in") }
+    }
+    .id("E1")
+    HStack(alignment: .top, spacing: 8) {
+      VStack(alignment: .leading, spacing: 6) {
+        Text("Joinery   Dado and rabbet")
+        Text("Back   1/4 in, in a groove")
+        Text("Made from 3/4 in birch plywood")
       }
       .id("E2")
-      HStack(spacing: 8) { Text("Panels").bold(); Callout(3) }
-      VStack(spacing: 0) {
-        PanelRow(name: "Top"); PanelRow(name: "Bottom"); PanelRow(name: "Left side"); PanelRow(name: "Right side"); PanelRow(name: "Back")
-      }
-      .frame(maxWidth: .infinity).background(.surface).border(.separator).id("E3")
+      Callout(2)
     }
-    .frame(width: 350)
-    VStack(alignment: .leading, spacing: 10) {
-      Text("Drawers").font(.headline)
-      HStack(alignment: .top, spacing: 12) {
-        HStack(alignment: .top, spacing: 12) {
-          HStack(spacing: 6) { Label("Count"); SpinBox(value: 3).frame(width: 60) }
-          Label("Heights")
-          PictureChoice(picture: "DLG-WOOD-01/even.svg", name: "Even", width: 108)
-          PictureChoice(picture: "DLG-WOOD-01/graduated.svg", name: "Graduated (smallest on top)", width: 196, selected: true)
-        }
-        .id("E4")
-        Callout(4)
-      }
-      HStack(spacing: 8) { Label("Slides").frame(width: 48); ComboBox(items: ["Side mount, 22 in, 1/2 in gap"], currentText: "Side mount, 22 in, 1/2 in gap").id("E5"); Callout(5) }
-      HStack(alignment: .top, spacing: 12) {
-        VStack(alignment: .leading, spacing: 8) {
-          HStack(spacing: 8) { Label("Boxes").frame(width: 48); ComboBox(items: ["1/2 in plywood, rabbet joints"], currentText: "1/2 in plywood, rabbet joints").frame(width: 230) }
-          HStack(alignment: .top, spacing: 8) {
-            Label("Fronts").frame(width: 48)
-            PictureChoice(picture: "DLG-WOOD-01/overlay.svg", name: "Overlay 3/8 in", width: 118, selected: true).pointer(.arrow, alignment: .center)
-            PictureChoice(picture: "DLG-WOOD-01/inset.svg", name: "Inset", width: 108)
-          }
-        }
-        .id("E6")
-        Callout(6)
-      }
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  Side(when: "A part of the cabinet is selected") {
+    Text("3/4 in birch plywood")
+    Text("Finished 20.08 in × 26 in × 0.71 in")
+    HStack(spacing: 8) { Text("Cabinet 1").bold(); Callout(3) }
+    VStack(alignment: .leading, spacing: 6) {
+      PanelRow(name: "Top"); PanelRow(name: "Bottom"); PanelRow(name: "Left side"); PanelRow(name: "Right side"); PanelRow(name: "Back")
+    }
+    .id("E3")
+    Text("Top").bold()
+    FormLayout {
+      FormRow("Sheet") { ComboBox(items: ["3/4 in birch plywood"], currentText: "3/4 in birch plywood") }
+      FormRow("Front edge") { LineEdit("0 in") }
+      FormRow("Finished") { Label("20.08 in × 26 in × 0.71 in") }
+    }
+    HStack(spacing: 8) { PushButton("Change size"); PushButton("Add drawers") }
+  }
+  Side(when: "The tool Drawers") {
+    Text("Drawers").font(.headline)
+    Text("In Cabinet 1")
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 6) { Label("Drawers"); SpinBox(value: 3).frame(width: 60); Callout(4) }
+      Text("Heights").bold()
       HStack(alignment: .top, spacing: 8) {
-        Image("DLG-WOOD-01/section.svg").frame(width: 460, height: 240).border(.separator).id("E7")
-        Callout(7)
+        PictureChoice(picture: "DLG-WOOD-01/even.svg", name: "Even", width: 130)
+        PictureChoice(picture: "DLG-WOOD-01/graduated.svg", name: "Graduated", width: 130, selected: true)
       }
     }
-    .frame(width: 530)
+    .id("E4")
+    HStack(spacing: 8) { Label("Slides"); ComboBox(items: ["Longest that fits: 24 in", "22 in, 1/2 in gap"], currentText: "22 in, 1/2 in gap").id("E5"); Callout(5) }
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 8) { Text("Fronts").bold(); Callout(6) }
+      HStack(alignment: .top, spacing: 8) {
+        PictureChoice(picture: "DLG-WOOD-01/overlay.svg", name: "Overlay", width: 130, selected: true)
+        PictureChoice(picture: "DLG-WOOD-01/inset.svg", name: "Inset", width: 130)
+      }
+      Text("Boxes   1/2 in, rabbet joints")
+    }
+    .id("E6")
+    HStack(alignment: .top, spacing: 6) { Image("DLG-WOOD-01/section.svg").resizable().frame(width: 250, height: 130).id("E7"); Callout(7) }
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
   }
-  HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
 }
-.padding(16).frame(width: 940)
+.padding(16)
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Three numbers in, five panels out, and a list that shows what was made (UF-02).
+
+The two tools stand in the Properties, as every other tool does, so that the ghost in the view stays in sight while the sizes are typed; the list of panels stands in the properties of any part of the cabinet. The picture shows the three of them side by side; in the window one is there at a time.
--- a/section.svg
+++ b/section.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 460 240" width="460" height="240" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="460" height="240" fill="#f7f8fa"/><defs><pattern id="w" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="6" height="6" fill="#e5d8bf"/><path d="M0 0v6" stroke="#b8a888"/></pattern></defs><g fill="url(#w)" stroke="#6b7278" stroke-width="1.3"><path d="M40 50h24v130H40zM396 50h24v130h-24z"/><path d="M84 50h14v112H84zM362 50h14v112h-14zM98 148h264v14H98z"/><path d="M52 184h356v20H52z"/></g><g fill="#d4d9de" stroke="#6b7278"><path d="M64 66h20v96H64zM376 66h20v96h-20z"/></g><g stroke="#b8a888" stroke-dasharray="4 3"><path d="M34 50h30M84 50h14M362 50h14M396 50h30"/></g><path d="M64 40L84 40" fill="none" stroke="#1f6fd0" stroke-width="2"/><path d="M376 40L396 40" fill="none" stroke="#1f6fd0" stroke-width="2"/><path d="M64 34L64 62" fill="none" stroke="#1f6fd0"/><path d="M84 34L84 62" fill="none" stroke="#1f6fd0"/><path d="M376 34L376 62" fill="none" stroke="#1f6fd0"/><path d="M396 34L396 62" fill="none" stroke="#1f6fd0"/><rect x="33.5" y="9" width="81" height="21" rx="3" fill="#fff" /><text x="74" y="24" text-anchor="middle" fill="#222" >1/2 in gap</text><rect x="345.5" y="9" width="81" height="21" rx="3" fill="#fff" /><text x="386" y="24" text-anchor="middle" fill="#222" >1/2 in gap</text><path d="M98 100L362 100" fill="none" stroke="#444"/><path d="M98 95L98 105" fill="none" stroke="#444"/><path d="M362 95L362 105" fill="none" stroke="#444"/><rect x="148.1" y="89" width="163.8" height="21" rx="3" fill="#fff" /><text x="230" y="104" text-anchor="middle" fill="#222" >Drawer box 18 19/32 in</text><path d="M52 206L52 222" fill="none" stroke="#1f6fd0"/><path d="M64 182L64 222" fill="none" stroke="#1f6fd0"/><path d="M52 218L64 218" fill="none" stroke="#1f6fd0" stroke-width="2"/><rect x="73.7" y="210" width="108.6" height="21" rx="3" fill="#fff" /><text x="128" y="225" text-anchor="middle" fill="#222" >Overlay 3/8 in</text><text x="230" y="199" text-anchor="middle" fill="#222" >Front</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 460 240" width="460" height="240" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="460" height="240" fill="#f7f8fa"/><defs><pattern id="w" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="6" height="6" fill="#e5d8bf"/><path d="M0 0v6" stroke="#b8a888"/></pattern></defs><g fill="url(#w)" stroke="#6b7278" stroke-width="1.3"><path d="M40 50h24v130H40zM396 50h24v130h-24z"/><path d="M84 50h14v112H84zM362 50h14v112h-14zM98 148h264v14H98z"/><path d="M52 184h356v20H52z"/></g><g fill="#d4d9de" stroke="#6b7278"><path d="M64 66h20v96H64zM376 66h20v96h-20z"/></g><g stroke="#b8a888" stroke-dasharray="4 3"><path d="M34 50h30M84 50h14M362 50h14M396 50h30"/></g><path d="M64 40L84 40" fill="none" stroke="#1f6fd0" stroke-width="2"/><path d="M376 40L396 40" fill="none" stroke="#1f6fd0" stroke-width="2"/><path d="M64 34L64 62" fill="none" stroke="#1f6fd0"/><path d="M84 34L84 62" fill="none" stroke="#1f6fd0"/><path d="M376 34L376 62" fill="none" stroke="#1f6fd0"/><path d="M396 34L396 62" fill="none" stroke="#1f6fd0"/><rect x="33.5" y="9" width="81" height="21" rx="3" fill="#fff" /><text x="74" y="24" text-anchor="middle" fill="#222" >1/2 in slide gap</text><rect x="345.5" y="9" width="81" height="21" rx="3" fill="#fff" /><text x="386" y="24" text-anchor="middle" fill="#222" >1/2 in gap</text><path d="M98 100L362 100" fill="none" stroke="#444"/><path d="M98 95L98 105" fill="none" stroke="#444"/><path d="M362 95L362 105" fill="none" stroke="#444"/><rect x="148.1" y="89" width="163.8" height="21" rx="3" fill="#fff" /><text x="230" y="104" text-anchor="middle" fill="#222" >Drawer box</text><path d="M52 206L52 222" fill="none" stroke="#1f6fd0"/><path d="M64 182L64 222" fill="none" stroke="#1f6fd0"/><path d="M52 218L64 218" fill="none" stroke="#1f6fd0" stroke-width="2"/><rect x="73.7" y="210" width="108.6" height="21" rx="3" fill="#fff" /><text x="128" y="225" text-anchor="middle" fill="#222" >3/8 in overlay</text><text x="230" y="199" text-anchor="middle" fill="#222" >Front</text></svg>
\ No newline at end of file
```
