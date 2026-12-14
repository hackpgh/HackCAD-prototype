---
id: SCR-ASM-03.CR-1
target: SCR-ASM-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 4319d7eaddbf
to: fc4d15b652b6
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,62 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/motion"
+@Screen(title: "Bill of materials", id: "SCR-ASM-03", device: .fit, chrome: "windows", window: "dialog")
+
+struct BomGroup: View {
+  var process: String
+  var name: String
+  var rows: [Any]
+  var body: some View {
+    VStack(alignment: .leading, spacing: 4) {
+      HStack(spacing: 8) { Text(name).font(.headline); ProcessChip(process: process) }
+      TableWidget(columns: ["Qty", "Name", "Size", "Material", "Supplier part"], rows: rows).frame(maxWidth: .infinity)
+    }
+    .frame(maxWidth: .infinity)
+  }
+}
+
+VBoxLayout(spacing: 12) {
+  VStack(alignment: .leading, spacing: 14) {
+    HStack { Text("camera slider").font(.title2); Spacer(); Text("Bill of materials · Page 1 of 1").foregroundStyle(.secondary) }
+    HStack(alignment: .top, spacing: 8) {
+      VStack(alignment: .leading, spacing: 14) {
+        VStack(alignment: .leading, spacing: 4) {
+          HStack(spacing: 8) { Text("Print").font(.headline); ProcessChip(process: "print"); Callout(1); Spacer(); Text("Rows").foregroundStyle(.secondary); Callout(2) }
+          TableWidget(columns: ["Qty", "Name", "Size", "Material", "Supplier part"], rows: [
+            [2, "End plate", "124 × 78 × 8 mm", "PETG", ""], [1, "Carriage", "128 × 110 × 6 mm", "PETG", ""],
+            [1, "Pan gear 60T", "Ø62 × 8 mm", "PLA", ""], [1, "Pinion 20T", "Ø22 × 8 mm", "PLA", ""]]).frame(maxWidth: .infinity).id("E2")
+        }
+        .frame(maxWidth: .infinity)
+        HStack(alignment: .top, spacing: 16) {
+          VStack(alignment: .leading, spacing: 4) {
+            HStack(spacing: 8) { Text("Cut").font(.headline); ProcessChip(process: "cut") }
+            TableWidget(columns: ["Qty", "Name", "Cut length", "Material"], rows: [[1, "Rail 2040", "600 mm", "Aluminium"]])
+          }
+          .frame(maxWidth: .infinity)
+          VStack(alignment: .leading, spacing: 4) {
+            HStack(spacing: 8) { Text("Cut list").font(.headline); Callout(3) }
+            TableWidget(columns: ["Stock", "Length", "Pieces"], rows: [["2040 V-slot extrusion", "600 mm", 1]]).id("E3")
+          }
+          .frame(width: 330)
+        }
+        BomGroup(process: "bought", name: "Buy", rows: [
+          [2, "NEMA 17", "42 × 42 × 34 mm", "", "NEMA 17 stepper"], [4, "V-wheel kit", "M5 bolt", "", "V-wheel kit"],
+          [1, "GT2 pulley 20T", "5 mm bore", "", "GT2 pulley 20T"], [1, "Bearing", "8 × 22 × 7 mm", "", "608"], [2, "TMC2209 driver", "Stepstick carrier", "", "TMC2209"]])
+      }
+      .id("E1").frame(maxWidth: .infinity)
+    }
+    VStack(alignment: .leading, spacing: 4) {
+      HStack(spacing: 8) { Text("Cables and belts").font(.headline); Callout(4) }
+      TableWidget(columns: ["Qty", "Name", "Length to buy", "Spare included"], rows: [[1, "GT2 belt 6 mm, open", "1,450 mm", "5%"], [1, "Pan motor cable", "1,210 mm", "10%"]]).frame(maxWidth: .infinity).id("E4")
+    }
+    .frame(maxWidth: .infinity)
+  }
+  .padding(22).frame(width: 860).background(.surface).border(.separator)
+  HStack(spacing: 8) {
+    Label("Paper"); RadioButton("Letter", checked: true); RadioButton("A4")
+    Spacer()
+    HStack(spacing: 8) { PushButton("Print", default: true); PushButton("PDF"); PushButton("CSV") }.id("E5"); Callout(5)
+  }
+}
+.padding(14).frame(width: 890)
```
