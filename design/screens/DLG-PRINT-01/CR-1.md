---
id: DLG-PRINT-01.CR-1
target: DLG-PRINT-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 94f7f4328b48
to: ec7a0e7df44a
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/bedslinger.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 84 64" width="84" height="64" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="84" height="64" fill="#f1f3f5"/><rect x="14" y="50" width="56" height="7" fill="#5b636b" stroke="#39414a" stroke-width="1.3" /><rect x="20" y="10" width="5" height="40" fill="#c9ced3" stroke="#6b7278" stroke-width="1.3" /><rect x="59" y="10" width="5" height="40" fill="#c9ced3" stroke="#6b7278" stroke-width="1.3" /><rect x="20" y="7" width="44" height="6" fill="#c9ced3" stroke="#6b7278" stroke-width="1.3" /><rect x="18" y="24" width="48" height="5" fill="#8d96a0" stroke="#6b7278" stroke-width="1.3" /><rect x="36" y="20" width="12" height="14" fill="#39414a" stroke="#6b7278" stroke-width="1.3" /><path d="M39 34L45 34L42 39z" fill="#39414a" stroke="#6b7278" stroke-width="1.3" /><rect x="24" y="45" width="36" height="4" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" /></svg>
\ No newline at end of file
--- /dev/null
+++ b/enclosed.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 84 64" width="84" height="64" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="84" height="64" fill="#f1f3f5"/><rect x="22" y="18" width="42" height="42" rx="3" fill="#5b636b" stroke="#39414a" stroke-width="1.3" /><rect x="27" y="24" width="32" height="30" fill="#e9ecef" stroke="#39414a" stroke-width="1.3" /><rect x="27" y="30" width="32" height="3" fill="#8d96a0" stroke="#6b7278" stroke-width="1.3" /><rect x="38" y="28" width="10" height="10" fill="#39414a" stroke="#6b7278" stroke-width="1.3" /><rect x="31" y="47" width="24" height="4" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" /><rect x="24" y="4" width="38" height="13" rx="3" fill="#d4d9de" stroke="#39414a" stroke-width="1.3" /><circle cx="30" cy="10.5" r="3" fill="#c3c8cd" stroke="#39414a" stroke-width="1" /><circle cx="38.7" cy="10.5" r="3" fill="#fff" stroke="#39414a" stroke-width="1" /><circle cx="47.4" cy="10.5" r="3" fill="#343a41" stroke="#39414a" stroke-width="1" /><circle cx="56.1" cy="10.5" r="3" fill="#eadfae" stroke="#39414a" stroke-width="1" /></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,51 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/output"
+@Screen(title: "Printer", id: "DLG-PRINT-01", device: .fit, chrome: "windows", window: "dialog")
+
+struct PrinterCard: View {
+  var picture: String
+  var name: String
+  var bed: String
+  var slots: String
+  var selected: Bool = false
+  var body: some View {
+    HStack(spacing: 12) {
+      Image(picture).resizable().frame(width: 84, height: 64)
+      VStack(alignment: .leading, spacing: 3) { Text(name).bold(); Text(bed); Text(slots).foregroundStyle(.secondary) }
+      Spacer()
+      if selected { Text("✓").bold() }
+    }
+    .padding(8).frame(maxWidth: .infinity).background(.surface)
+    .border(selected ? .blue : .separator, width: selected ? 3 : 1).cornerRadius(4)
+  }
+}
+
+VStack(alignment: .leading, spacing: 14) {
+  HStack(alignment: .top, spacing: 20) {
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 8) { Text("Printers").bold(); Callout(1) }
+      VStack(spacing: 8) {
+        PrinterCard(picture: "DLG-PRINT-01/bedslinger.svg", name: "Prusa MK4", bed: "250 × 210 × 220 mm", slots: "1 slot")
+        PrinterCard(picture: "DLG-PRINT-01/enclosed.svg", name: "Bambu P1S + AMS", bed: "256 × 256 × 256 mm", slots: "4 slots")
+        PrinterCard(picture: "DLG-PRINT-01/bedslinger.svg", name: "My Prusa MK4", bed: "250 × 210 × 220 mm", slots: "1 slot", selected: true)
+      }
+      .id("E1")
+    }
+    .frame(width: 310)
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 8) { Text("My Prusa MK4").bold(); Callout(2) }
+      TableWidget(columns: ["Setting", "Value", "From"], rows: [["Build volume", "250 × 210 × 220 mm", "Prusa MK4 profile"], ["Nozzle", "0.4 mm", "Prusa MK4 profile"], ["Slots", "1", "Prusa MK4 profile"]]).id("E2")
+      HStack(spacing: 8) { Text("Clearances").bold(); Callout(3) }.padding(.top, 8)
+      TableWidget(columns: ["Clearance", "Value", "Name", "From"], rows: [
+        ["Tight · press fits", "0.05 mm", "printer.press", "Prusa MK4 profile"],
+        ["Normal · sliding fits", "0.22 mm", "printer.slip", "from Test fit, 3 Dec"],
+        ["Loose · print-in-place hinges", "0.3 mm", "printer.run", "from Test fit, 3 Dec"],
+        ["Clearance · drop-in parts", "0.25 mm", "printer.clear", "Prusa MK4 profile"]]).id("E3")
+      HStack(spacing: 8) { PushButton("Edit clearances").id("E4"); Callout(4) }
+    }
+    .frame(width: 560)
+  }
+  HStack(spacing: 8) { Spacer(); PushButton("Use this printer", default: true).state(.focused).id("E5"); Callout(5) }
+}
+.padding(16).frame(width: 924)
```
