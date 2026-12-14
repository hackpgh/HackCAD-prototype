---
id: DLG-WOOD-01.CR-1
target: DLG-WOOD-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 23b6de127713
to: d24a61e2be41
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/even.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 64" width="96" height="64" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="96" height="64" fill="#f1f3f5"/><rect x="24" y="5" width="48" height="54" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><rect x="27" y="8" width="42" height="15" fill="#f3ead6" stroke="#6b7278"/><path d="M42 15.5h12" stroke="#444" stroke-width="2"/><rect x="27" y="24.5" width="42" height="15" fill="#f3ead6" stroke="#6b7278"/><path d="M42 32.0h12" stroke="#444" stroke-width="2"/><rect x="27" y="41" width="42" height="15" fill="#f3ead6" stroke="#6b7278"/><path d="M42 48.5h12" stroke="#444" stroke-width="2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/graduated.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 64" width="96" height="64" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="96" height="64" fill="#f1f3f5"/><rect x="24" y="5" width="48" height="54" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3"/><rect x="27" y="8" width="42" height="10" fill="#f3ead6" stroke="#6b7278"/><path d="M42 13.0h12" stroke="#444" stroke-width="2"/><rect x="27" y="19.5" width="42" height="15" fill="#f3ead6" stroke="#6b7278"/><path d="M42 27.0h12" stroke="#444" stroke-width="2"/><rect x="27" y="36" width="42" height="20" fill="#f3ead6" stroke="#6b7278"/><path d="M42 46.0h12" stroke="#444" stroke-width="2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/inset.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 64" width="96" height="64" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="96" height="64" fill="#f1f3f5"/><path d="M14 8h8v36h-8zM74 8h8v36h-8zM22 8h52v4H22z" fill="#d8cdb8" stroke="#6b7278"/><rect x="24" y="36" width="48" height="8" fill="#8db9ec" stroke="#1f6fd0"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,74 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "Cabinet and Drawers", id: "DLG-WOOD-01", device: .fit, chrome: "windows", window: "dialog")
+
+// A panel the cabinet made, with its two buttons.
+struct PanelRow: View {
+  var name: String
+  var hovered: Bool = false
+  var body: some View {
+    HStack(spacing: 6) { Text(name).bold(hovered); Spacer(); PushButton("Edit joint"); PushButton("Edit panel") }
+      .padding(5).frame(maxWidth: .infinity)
+  }
+}
+
+VBoxLayout(spacing: 14) {
+  HStack(alignment: .top, spacing: 20) {
+    VStack(alignment: .leading, spacing: 10) {
+      Text("Cabinet").font(.headline)
+      HStack(spacing: 8) { Text("Outside size").bold(); Callout(1) }
+      FormLayout {
+        FormRow("Width:") { LineEdit("mill_w + 2*clear"); Label("= 21 in") }
+        FormRow("Depth:") { LineEdit("mill_d + 2*clear + 6"); Label("= 26 in") }
+        FormRow("Height:") { LineEdit("top_h - 3"); Label("= 27 in") }
+      }
+      .id("E1")
+      HStack(spacing: 8) { Text("Joinery and Back").bold(); Callout(2) }
+      FormLayout {
+        FormRow("Joinery:") { ComboBox(items: ["Dado and rabbet"], currentText: "Dado and rabbet") }
+        FormRow("Back:") { ComboBox(items: ["1/4 in, in a groove"], currentText: "1/4 in, in a groove") }
+      }
+      .id("E2")
+      HStack(spacing: 8) { Text("Panels").bold(); Callout(3) }
+      VStack(spacing: 0) {
+        PanelRow(name: "Top"); PanelRow(name: "Bottom"); PanelRow(name: "Left side"); PanelRow(name: "Right side"); PanelRow(name: "Back")
+      }
+      .frame(maxWidth: .infinity).background(.surface).border(.separator).id("E3")
+    }
+    .frame(width: 350)
+    VStack(alignment: .leading, spacing: 10) {
+      Text("Drawers").font(.headline)
+      HStack(alignment: .top, spacing: 12) {
+        HStack(alignment: .top, spacing: 12) {
+          HStack(spacing: 6) { Label("Count"); SpinBox(value: 3).frame(width: 60) }
+          Label("Heights")
+          PictureChoice(picture: "DLG-WOOD-01/even.svg", name: "Even", width: 108)
+          PictureChoice(picture: "DLG-WOOD-01/graduated.svg", name: "Graduated (smallest on top)", width: 196, selected: true)
+        }
+        .id("E4")
+        Callout(4)
+      }
+      HStack(spacing: 8) { Label("Slides").frame(width: 48); ComboBox(items: ["Side mount, 22 in, 1/2 in gap"], currentText: "Side mount, 22 in, 1/2 in gap").id("E5"); Callout(5) }
+      HStack(alignment: .top, spacing: 12) {
+        VStack(alignment: .leading, spacing: 8) {
+          HStack(spacing: 8) { Label("Boxes").frame(width: 48); ComboBox(items: ["1/2 in plywood, rabbet joints"], currentText: "1/2 in plywood, rabbet joints").frame(width: 230) }
+          HStack(alignment: .top, spacing: 8) {
+            Label("Fronts").frame(width: 48)
+            PictureChoice(picture: "DLG-WOOD-01/overlay.svg", name: "Overlay 3/8 in", width: 118, selected: true).pointer(.arrow, alignment: .center)
+            PictureChoice(picture: "DLG-WOOD-01/inset.svg", name: "Inset", width: 108)
+          }
+        }
+        .id("E6")
+        Callout(6)
+      }
+      HStack(alignment: .top, spacing: 8) {
+        Image("DLG-WOOD-01/section.svg").frame(width: 460, height: 240).border(.separator).id("E7")
+        Callout(7)
+      }
+    }
+    .frame(width: 530)
+  }
+  HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+}
+.padding(16).frame(width: 940)
--- /dev/null
+++ b/overlay.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 64" width="96" height="64" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="96" height="64" fill="#f1f3f5"/><path d="M14 8h8v36h-8zM74 8h8v36h-8zM22 8h52v4H22z" fill="#d8cdb8" stroke="#6b7278"/><rect x="17" y="46" width="62" height="8" fill="#8db9ec" stroke="#1f6fd0"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/section.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 460 240" width="460" height="240" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="460" height="240" fill="#f7f8fa"/><defs><pattern id="w" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="6" height="6" fill="#e5d8bf"/><path d="M0 0v6" stroke="#b8a888"/></pattern></defs><g fill="url(#w)" stroke="#6b7278" stroke-width="1.3"><path d="M40 50h24v130H40zM396 50h24v130h-24z"/><path d="M84 50h14v112H84zM362 50h14v112h-14zM98 148h264v14H98z"/><path d="M52 184h356v20H52z"/></g><g fill="#d4d9de" stroke="#6b7278"><path d="M64 66h20v96H64zM376 66h20v96h-20z"/></g><g stroke="#b8a888" stroke-dasharray="4 3"><path d="M34 50h30M84 50h14M362 50h14M396 50h30"/></g><path d="M64 40L84 40" fill="none" stroke="#1f6fd0" stroke-width="2"/><path d="M376 40L396 40" fill="none" stroke="#1f6fd0" stroke-width="2"/><path d="M64 34L64 62" fill="none" stroke="#1f6fd0"/><path d="M84 34L84 62" fill="none" stroke="#1f6fd0"/><path d="M376 34L376 62" fill="none" stroke="#1f6fd0"/><path d="M396 34L396 62" fill="none" stroke="#1f6fd0"/><rect x="33.5" y="9" width="81" height="21" rx="3" fill="#fff" /><text x="74" y="24" text-anchor="middle" fill="#222" >1/2 in gap</text><rect x="345.5" y="9" width="81" height="21" rx="3" fill="#fff" /><text x="386" y="24" text-anchor="middle" fill="#222" >1/2 in gap</text><path d="M98 100L362 100" fill="none" stroke="#444"/><path d="M98 95L98 105" fill="none" stroke="#444"/><path d="M362 95L362 105" fill="none" stroke="#444"/><rect x="148.1" y="89" width="163.8" height="21" rx="3" fill="#fff" /><text x="230" y="104" text-anchor="middle" fill="#222" >Drawer box 18 19/32 in</text><path d="M52 206L52 222" fill="none" stroke="#1f6fd0"/><path d="M64 182L64 222" fill="none" stroke="#1f6fd0"/><path d="M52 218L64 218" fill="none" stroke="#1f6fd0" stroke-width="2"/><rect x="73.7" y="210" width="108.6" height="21" rx="3" fill="#fff" /><text x="128" y="225" text-anchor="middle" fill="#222" >Overlay 3/8 in</text><text x="230" y="199" text-anchor="middle" fill="#222" >Front</text></svg>
\ No newline at end of file
```
