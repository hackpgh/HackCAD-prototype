---
id: DLG-LIB-02.CR-1
target: DLG-LIB-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 1f40d2912751
to: 2cb1cbb6884e
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,37 @@
+import QtWidgets
+import "hackcad/shell"
+@Screen(title: "Publish as sample project", id: "DLG-LIB-02", device: .fit, chrome: "windows", window: "dialog")
+
+VBoxLayout(alignment: .leading, spacing: 14) {
+  HStack(alignment: .top, spacing: 24) {
+    VStack(alignment: .leading, spacing: 12) {
+      HStack(spacing: 8) { Label("Gallery:").frame(width: 66); ComboBox(items: ["HackPGH gallery", "My samples"], currentText: "HackPGH gallery").frame(width: 260).id("E2"); Callout(2) }
+      HStack(spacing: 8) {
+        VStack(alignment: .leading, spacing: 8) {
+          HStack(spacing: 8) { Label("Title:").frame(width: 66); LineEdit("Flying toaster").frame(width: 260) }
+          HStack(alignment: .top, spacing: 8) { Label("Description:").frame(width: 66); PlainTextEdit(plainText: "A desk toy with flapping wings, driven by one small gear motor.", rows: 3).frame(width: 260) }
+        }
+        .id("E1")
+        Callout(1)
+      }
+      HStack(spacing: 8) { Text("Include").bold(); Callout(3) }
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) { CheckBox("Motion study", checked: true).frame(width: 110); Text("the flapping wings and their drive").foregroundStyle(.secondary) }
+        HStack(spacing: 8) { CheckBox("Print plates", checked: true).frame(width: 110); Text("the parts laid out to print").foregroundStyle(.secondary) }
+        HStack(spacing: 8) { CheckBox("Pin map", checked: true).frame(width: 110); Text("which wire goes to which pin").foregroundStyle(.secondary) }
+      }
+      .id("E3")
+    }
+    .frame(width: 380)
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 8) { Text("Picture").bold(); Callout(4) }
+      VStack(alignment: .leading, spacing: 8) {
+        Image("DLG-LIB-02/toaster.svg").resizable().frame(width: 300, height: 170).border(.separator)
+        HStack(spacing: 12) { RadioButton("From the current view"); RadioButton("Moving", checked: true) }
+      }
+      .id("E4")
+    }
+  }
+  HStack(spacing: 8) { Spacer(); PushButton("Publish", default: true).id("E5"); Callout(5) }
+}
+.padding(16).frame(width: 740)
--- /dev/null
+++ b/toaster.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 300 170" width="300" height="170" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="300" height="170" fill="#f1f3f5"/><g transform="translate(0 6)"><g stroke="#6b7278" stroke-width="2" stroke-linejoin="round"><path d="M84 70C54 30 34 34 22 62c20-6 34 2 60 26z" fill="#fff"/><path d="M216 70c30-40 50-36 62-8-20-6-34 2-60 26z" fill="#fff"/><path d="M36 58c14-6 30 0 46 18M264 58c-14-6-30 0-46 18" fill="none"/><rect x="112" y="34" width="32" height="22" rx="5" fill="#d8b98a"/><rect x="156" y="34" width="32" height="22" rx="5" fill="#d8b98a"/><rect x="82" y="50" width="136" height="84" rx="18" fill="#9cc3ee"/><path d="M100 60h100" stroke-width="4"/><rect x="206" y="78" width="22" height="9" rx="3" fill="#5d646b"/><circle cx="108" cy="116" r="7" fill="#f4f6f7"/><path d="M98 134v8h22v-8M180 134v8h22v-8" fill="#5d646b"/></g></g></svg>
\ No newline at end of file
```
