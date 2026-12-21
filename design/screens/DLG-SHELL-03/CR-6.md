---
id: DLG-SHELL-03.CR-6
target: DLG-SHELL-03
kind: clarification
version: 0.16.7
date: 2026-12-21
issue: "#307"
summary: "design audit (#307): E clauses tagged in the mockups; a flow for each use case of a built feature"
pins: [definition@0.11.1]
from: 93a39e212cba
to: b4cd2b1a7e43
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,24 +5,32 @@
 
-HStack(alignment: .top, spacing: 16) {
+VStack(alignment: .leading, spacing: 10) {
+  HStack(alignment: .top, spacing: 16) {
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 6) { PageRow(name: "Appearance", current: true) }
+      HStack(spacing: 6) { PageRow(name: "Navigation").id("E2"); Callout(2) }
+      HStack(spacing: 6) { PageRow(name: "Learning").id("E3").ref("F-TYPE-4.AC3"); Callout(3) }
+      HStack(spacing: 6) { PageRow(name: "Files").id("E4"); Callout(4) }
+      HStack(spacing: 6) { PageRow(name: "Tester reports").id("E5"); Callout(5) }
+      HStack(spacing: 6) { PageRow(name: "Network").id("E6"); Callout(6) }
+      Spacer()
+    }
+    .padding(8).frame(width: 186, height: 250).background(.surface).border(.separator)
+    VStack(alignment: .leading, spacing: 14) {
+      HStack(spacing: 8) { Text("Appearance").font(.headline); Callout(1) }
+      FormLayout {
+        FormRow("Theme:") { HStack(spacing: 12) { RadioButton("System", checked: true); RadioButton("Light"); RadioButton("Dark"); RadioButton("High contrast") } }
+        FormRow("Interface scale:") { ComboBox(items: ["100 %", "125 %", "150 %", "175 %", "200 %"], currentText: "100 %").frame(width: 160) }
+        FormRow("Language:") { ComboBox(items: ["English"], currentText: "English").frame(width: 220) }
+      }
+      Spacer()
+    }
+    .frame(width: 440, height: 250).id("E1").ref("F-APP-5.AC5")
+  }
+  .padding(16).frame(width: 680)
   VStack(alignment: .leading, spacing: 6) {
-    HStack(spacing: 6) { PageRow(name: "Appearance", current: true) }
-    HStack(spacing: 6) { PageRow(name: "Navigation").id("E2"); Callout(2) }
-    HStack(spacing: 6) { PageRow(name: "Learning").id("E3").ref("F-TYPE-4.AC3"); Callout(3) }
-    HStack(spacing: 6) { PageRow(name: "Files").id("E4"); Callout(4) }
-    HStack(spacing: 6) { PageRow(name: "Tester reports").id("E5"); Callout(5) }
-    HStack(spacing: 6) { PageRow(name: "Network").id("E6"); Callout(6) }
-    Spacer()
+    Text("Page Navigation, under the table Mouse and trackpad").font(.caption).foregroundStyle(.secondary)
+    HStack(spacing: 6) { CheckBox("Bring a chosen step into view", checked: true).id("E7"); Callout(7) }
+    Text("When you choose a step, the view moves to it without zooming in. Shift+F does it any time.").font(.caption).foregroundStyle(.secondary)
   }
-  .padding(8).frame(width: 186, height: 250).background(.surface).border(.separator)
-  VStack(alignment: .leading, spacing: 14) {
-    HStack(spacing: 8) { Text("Appearance").font(.headline); Callout(1) }
-    FormLayout {
-      FormRow("Theme:") { HStack(spacing: 12) { RadioButton("System", checked: true); RadioButton("Light"); RadioButton("Dark"); RadioButton("High contrast") } }
-      FormRow("Interface scale:") { ComboBox(items: ["100 %", "125 %", "150 %", "175 %", "200 %"], currentText: "100 %").frame(width: 160) }
-      FormRow("Language:") { ComboBox(items: ["English"], currentText: "English").frame(width: 220) }
-    }
-    Spacer()
-  }
-  .frame(width: 440, height: 250).id("E1").ref("F-APP-5.AC5")
+  .padding(8).background(.surface).border(.separator)
 }
-.padding(16).frame(width: 680)
```
