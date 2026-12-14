---
id: DLG-ELEC-08.CR-1
target: DLG-ELEC-08
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: d1eb7f308f9e
to: 77353058a034
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/display.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 520 300" width="520" height="300" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="520" height="300" fill="#f7f8fa"/><rect x="72" y="40" width="375.1" height="235.6" fill="#2f6f4f" stroke="#1d4a34" stroke-width="1.4" rx="4" /><circle cx="81.3" cy="49.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="81.3" cy="266.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="437.8" cy="49.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="437.8" cy="266.3" r="4.65" fill="#fff" stroke="#6b7278" stroke-width="1" /><rect x="98.66" y="53.02" width="334.8" height="200.88" fill="#1a2129" stroke="#111" stroke-width="1.3" /><text x="266.06" y="154.7" text-anchor="middle" fill="#fff" >Picture</text><path d="M165 22L165 40" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><path d="M165 53.02L165 73.02" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><path d="M160.0 32.0L170.0 32.0L165.0 40.0z" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.3" stroke-linejoin="round" /><path d="M160.0 61.0L170.0 61.0L165.0 53.0z" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.3" stroke-linejoin="round" /><path d="M152.6 40L177.4 40" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><path d="M152.6 53.02L177.4 53.02" stroke="#1f6fd0" stroke-width="2.4" fill="none" /><rect x="139.92" y="2.6" width="50.16" height="19.2" fill="#fff" stroke="#1f6fd0" stroke-width="1.2" rx="3" /><text x="165" y="16.4" text-anchor="middle" fill="#1f6fd0" font-size="12" >4.2 mm</text><rect x="196.31" y="282.2" width="126.48" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="259.55" y="296" text-anchor="middle" fill="#222" font-size="12" >Module 121 × 76 mm</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,46 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/elec"
+@Screen(title: "Measure my display", id: "DLG-ELEC-08", device: .fit, chrome: "windows", window: "dialog")
+
+struct Reading: View {
+  var label: String
+  var value: String
+  var body: some View {
+    HStack(spacing: 8) { Text("✓").foregroundStyle(.green); Text(label); Spacer(); Text(value).bold() }
+  }
+}
+
+VBoxLayout(spacing: 12) {
+  HStack(alignment: .top, spacing: 16) {
+    VStack(alignment: .leading, spacing: 8) {
+      Image("DLG-ELEC-08/display.svg").resizable().frame(width: 520, height: 300).id("E1")
+      HStack(spacing: 8) { Callout(1); Text("Measurement 7 of 7").foregroundStyle(.secondary); Spacer() }
+    }
+    .frame(width: 520)
+    HStack(alignment: .top, spacing: 8) {
+      VStack(alignment: .leading, spacing: 8) {
+        Reading(label: "Module width", value: "121 mm")
+        Reading(label: "Module height", value: "76 mm")
+        Reading(label: "Thickness", value: "6.5 mm")
+        Reading(label: "Picture width", value: "108 mm")
+        Reading(label: "Picture height", value: "64.8 mm")
+        Reading(label: "Module's left edge to the picture", value: "8.6 mm")
+        Divider()
+        Text("Module's top edge to the picture").bold()
+        LineEdit("4.2 mm").state(.focused)
+        Text("Rest the depth rod on the top edge and slide it to the picture.").font(.caption).foregroundStyle(.secondary)
+      }
+      .frame(width: 290).id("E2")
+      Callout(2)
+    }
+  }
+  HStack(spacing: 8) { Text("The picture is 2.1 mm right of centre and 1.4 mm above it.").bold().id("E3"); Callout(3); Spacer() }
+  Separator()
+  HBoxLayout(spacing: 8) {
+    Label("Name:"); LineEdit("My display").frame(width: 240).id("E4"); Callout(4)
+    Spacer()
+    PushButton("Cancel"); PushButton("Back"); PushButton("Save", default: true)
+  }
+}
+.padding(16).frame(width: 890)
```
