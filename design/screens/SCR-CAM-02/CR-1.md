---
id: SCR-CAM-02.CR-1
target: SCR-CAM-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 796a18dd94f1
to: 3e98c55ac446
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,76 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/cam"
+@Screen(title: "Operation panel", id: "SCR-CAM-02", device: .fit)
+
+HStack(alignment: .top, spacing: 16) {
+  ZStack { Image("SCR-CAM-02/outline.svg").resizable().frame(width: 530, height: 790) }
+  VStack(alignment: .leading, spacing: 10) {
+    HStack(spacing: 6) { Text("Contour · outline, tabs").bold(); Callout(1); Spacer(); Text("6 min").foregroundStyle(.secondary) }
+    Text("Contour: cuts around a shape to free it from the blank").foregroundStyle(.secondary).id("E1")
+    HStack(alignment: .top, spacing: 6) {
+      FormLayout {
+        FormRow("Shape:") { LineEdit("Side panel L") }
+        FormRow("Side:") { ComboBox(items: ["Outside", "Inside"], currentText: "Outside") }
+        FormRow("Depth:") { HStack { Text("23/32 in").foregroundStyle(.purple); Spacer() }.padding(.horizontal, 5).frame(width: 195, height: 24).background(.surface).border(.purple).cornerRadius(2) }
+      }
+      .frame(maxWidth: .infinity).id("E2")
+      Callout(2)
+    }
+    HStack(alignment: .top, spacing: 6) {
+      VStack(alignment: .leading, spacing: 6) {
+        BitCard(picture: "SCR-CAM-06/bit-flat.svg", name: "1/4 in flat upcut", note: "drawer B3")
+        HStack(spacing: 6) { PushButton("Use this tool", default: true); PushButton("Choose another") }
+      }
+      .frame(maxWidth: .infinity).id("E3").ref("F-CAM-3.AC1")
+      Callout(3)
+    }
+    HStack(spacing: 6) { Text("Cuts 3/4 in plywood, and clears chips upwards").frame(maxWidth: .infinity, alignment: .leading).id("E4"); Callout(4) }
+    HStack(alignment: .top, spacing: 6) {
+      VStack { Feeds(feed: "60 in/min", plunge: "20 in/min", chip: "0.0017 in", capped: true) }.frame(maxWidth: .infinity).id("E5").ref("F-CAM-3.AC4")
+      Callout(5)
+    }
+    HStack(alignment: .top, spacing: 6) {
+      VStack(alignment: .leading, spacing: 6) {
+        CheckBox("Tabs", checked: true)
+        FormLayout {
+          FormRow("Number:") { SpinBox(value: 6) }
+          FormRow("Width:") { LineEdit("1/2 in") }
+          FormRow("Height:") { LineEdit("1/8 in") }
+        }
+      }
+      .frame(maxWidth: .infinity).id("E7")
+      Callout(7)
+    }
+    HStack(alignment: .top, spacing: 6) {
+      VStack(alignment: .leading, spacing: 6) {
+        AmberLine(text: "The bit does not fit in 1 corner")
+        PushButton("Use a smaller bit")
+      }
+      .frame(maxWidth: .infinity, alignment: .leading).id("E8").ref("F-CAM-2.AC6")
+      Callout(8)
+    }
+  }
+  .padding(8).frame(width: 290).border(.separator)
+  VStack(alignment: .leading, spacing: 10) {
+    StateCaption(text: "When no bit in the library suits:")
+    VStack(alignment: .leading, spacing: 10) {
+      Text("Countersink · screws").bold()
+      FormLayout {
+        FormRow("Depth:") { LineEdit("3/16 in") }
+        FormRow("") { Link("Reset to model", destination: "#") }
+      }
+      HStack(alignment: .top, spacing: 6) {
+        VStack(alignment: .leading, spacing: 8) {
+          AmberLine(text: "No 82° countersink in the space library. A 90° V-bit leaves the screw head about 0.01 in proud.")
+          HStack(spacing: 8) { PushButton("Use 90° V-bit", default: true); Text("Safe choice").bold().foregroundStyle(.green) }
+          PushButton("Add bit")
+        }
+        .padding(8).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.orange).cornerRadius(3).id("E6").ref("F-CAM-3.AC3")
+        Callout(6)
+      }
+    }
+    .padding(8).frame(width: 290).border(.separator)
+  }
+}
+.padding(16)
--- /dev/null
+++ b/outline.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 530 790" width="530" height="790" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="530" height="790" fill="#f7f8fa"/><path d="M66.5 50.5L291.5 50.5L291.5 725.5L66.5 725.5z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.2" stroke-linejoin="round" fill-opacity=".16" stroke-dasharray="6 4"/><path d="M80 64L278 64L278 712L143 712L143 649L80 649z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M80 226L278 226L278 239L80 239z" fill="#b9aa88" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><path d="M80 388L278 388L278 401L80 401z" fill="#b9aa88" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><path d="M80 550L278 550L278 563L80 563z" fill="#b9aa88" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><path d="M76 60L282 60L282 716L139 716L139 653L76 653z" fill="none" stroke="#1f6fd0" stroke-width="2.2" stroke-linejoin="round" /><rect x="71" y="141" width="10" height="26" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><rect x="71" y="465" width="10" height="26" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><rect x="277" y="141" width="10" height="26" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><rect x="277" y="465" width="10" height="26" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><rect x="166" y="55" width="26" height="10" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><rect x="193" y="711" width="26" height="10" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><g><circle cx="310" cy="154" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="310" y="158.6" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">7</text></g><circle cx="143" cy="649" r="11" fill="none" stroke="#b86e00" stroke-width="2.5"/><path d="M154 646L350 614" stroke="#b86e00" stroke-width="1.2"/><clipPath id="d"><circle cx="430" cy="600" r="82"/></clipPath><g clip-path="url(#d)"><rect x="348" y="518" width="164" height="164" fill="#e6eef8"/><path d="M348 518h164v164H456V574H348z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.5"/><path d="M456 574v40a40 40 0 0 0-40-40z" fill="#f6c667" stroke="#b86e00" stroke-width="1.5"/><path d="M446 574l10 10M436 574l20 20M426 574l30 30" stroke="#b86e00"/><circle cx="416" cy="614" r="40" fill="#aab2ba" fill-opacity=".55" stroke="#5f676e" stroke-dasharray="4 3"/><path d="M416 720V614H310" stroke="#1f6fd0" stroke-width="2.4" fill="none"/></g><circle cx="430" cy="600" r="82" fill="none" stroke="#b86e00" stroke-width="2"/><g><circle cx="482" cy="556" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="482" y="560.6" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">8</text></g></svg>
\ No newline at end of file
```
