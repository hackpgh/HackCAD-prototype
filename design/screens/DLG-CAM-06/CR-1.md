---
id: DLG-CAM-06.CR-1
target: DLG-CAM-06
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 4ece968cda1f
to: 680e27c13b65
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/map.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 560 330" width="560" height="330" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="560" height="330" fill="#f7f8fa"/><clipPath id="r"><rect x="20" y="34" width="520" height="262" rx="34"/></clipPath><g clip-path="url(#r)"><rect x="20" y="34" width="520" height="262" fill="#e7eae4"/><rect x="20" y="34" width="104" height="87.3" fill="#dbe9f8" stroke="#fff" stroke-width="1"/><rect x="124" y="34" width="104" height="87.3" fill="#bcd6f2" stroke="#fff" stroke-width="1"/><rect x="228" y="34" width="104" height="87.3" fill="#98bfe9" stroke="#fff" stroke-width="1"/><rect x="332" y="34" width="104" height="87.3" fill="#98bfe9" stroke="#fff" stroke-width="1"/><rect x="436" y="34" width="104" height="87.3" fill="#dbe9f8" stroke="#fff" stroke-width="1"/><rect x="20" y="121.3" width="104" height="87.3" fill="#bcd6f2" stroke="#fff" stroke-width="1"/><rect x="124" y="121.3" width="104" height="87.3" fill="#6fa3dc" stroke="#fff" stroke-width="1"/><rect x="228" y="121.3" width="104" height="87.3" fill="#4a86cb" stroke="#fff" stroke-width="1"/><rect x="332" y="121.3" width="104" height="87.3" fill="#6fa3dc" stroke="#fff" stroke-width="1"/><rect x="436" y="121.3" width="104" height="87.3" fill="#bcd6f2" stroke="#fff" stroke-width="1"/><rect x="20" y="208.7" width="104" height="87.3" fill="#bcd6f2" stroke="#fff" stroke-width="1"/></g><rect x="20" y="34" width="520" height="262" rx="34" fill="none" stroke="#6b7278" stroke-width="1.4"/><circle cx="72" cy="56.7" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="72" y="61.2" text-anchor="middle" fill="#222" font-weight="700">1</text><rect x="37" y="72.7" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="72" y="88.2" text-anchor="middle" fill="#222">−0.04 mm</text><circle cx="176" cy="56.7" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="176" y="61.2" text-anchor="middle" fill="#222" font-weight="700">2</text><rect x="141" y="72.7" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="176" y="88.2" text-anchor="middle" fill="#222">+0.02 mm</text><circle cx="280" cy="56.7" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="280" y="61.2" text-anchor="middle" fill="#222" font-weight="700">3</text><rect x="245" y="72.7" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="280" y="88.2" text-anchor="middle" fill="#222">+0.06 mm</text><circle cx="384" cy="56.7" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="384" y="61.2" text-anchor="middle" fill="#222" font-weight="700">4</text><rect x="349" y="72.7" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="384" y="88.2" text-anchor="middle" fill="#222">+0.05 mm</text><circle cx="488" cy="56.7" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="488" y="61.2" text-anchor="middle" fill="#222" font-weight="700">5</text><rect x="453" y="72.7" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="488" y="88.2" text-anchor="middle" fill="#222">−0.01 mm</text><circle cx="72" cy="144" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="72" y="148.5" text-anchor="middle" fill="#222" font-weight="700">6</text><rect x="37" y="160" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="72" y="175.5" text-anchor="middle" fill="#222">+0.03 mm</text><circle cx="176" cy="144" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="176" y="148.5" text-anchor="middle" fill="#222" font-weight="700">7</text><rect x="141" y="160" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="176" y="175.5" text-anchor="middle" fill="#222">+0.11 mm</text><circle cx="280" cy="144" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="280" y="148.5" text-anchor="middle" fill="#222" font-weight="700">8</text><rect x="245" y="160" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="280" y="175.5" text-anchor="middle" fill="#222">+0.17 mm</text><circle cx="384" cy="144" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="384" y="148.5" text-anchor="middle" fill="#222" font-weight="700">9</text><rect x="349" y="160" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="384" y="175.5" text-anchor="middle" fill="#222">+0.12 mm</text><circle cx="488" cy="144" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="488" y="148.5" text-anchor="middle" fill="#222" font-weight="700">10</text><rect x="453" y="160" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="488" y="175.5" text-anchor="middle" fill="#222">+0.04 mm</text><circle cx="72" cy="231.3" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="72" y="235.8" text-anchor="middle" fill="#222" font-weight="700">11</text><rect x="37" y="247.3" width="70" height="22" rx="3" fill="#fff" stroke="none"/><text x="72" y="262.8" text-anchor="middle" fill="#222">+0.01 mm</text><circle cx="176" cy="231.3" r="13" fill="#fff" stroke="#1f6fd0" stroke-width="3"/><text x="176" y="235.8" text-anchor="middle" fill="#222" font-weight="700">12</text><circle cx="280" cy="231.3" r="13" fill="#fff" stroke="#8a9197" stroke-width="1.4" stroke-dasharray="4 3"/><text x="280" y="235.8" text-anchor="middle" fill="#222" font-weight="700">13</text><circle cx="384" cy="231.3" r="13" fill="#fff" stroke="#8a9197" stroke-width="1.4" stroke-dasharray="4 3"/><text x="384" y="235.8" text-anchor="middle" fill="#222" font-weight="700">14</text><circle cx="488" cy="231.3" r="13" fill="#fff" stroke="#8a9197" stroke-width="1.4" stroke-dasharray="4 3"/><text x="488" y="235.8" text-anchor="middle" fill="#222" font-weight="700">15</text><text x="280" y="198" text-anchor="middle" fill="#14304f" font-weight="700" font-size="12">highest</text><text x="72" y="110.7" text-anchor="middle" fill="#14304f" font-weight="700" font-size="12">lowest</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,46 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/cam"
+@Screen(title: "Height map", id: "DLG-CAM-06", device: .fit, chrome: "windows", window: "dialog")
+
+VStack(alignment: .leading, spacing: 16) {
+  HStack(alignment: .top, spacing: 20) {
+    VStack(alignment: .leading, spacing: 10) {
+      HStack(spacing: 8) { Text("Map").bold(); Callout(5); Spacer(); AmberLine(text: "11 of 15 points").frame(width: 130) }
+      VStack(alignment: .leading, spacing: 8) {
+        Image("DLG-CAM-06/map.svg").resizable().frame(width: 560, height: 330)
+        HStack(spacing: 24) { Text("Highest: point 8, +0.17 mm"); Text("Lowest: point 1, −0.04 mm") }
+      }
+      .id("E5")
+    }
+    VStack(alignment: .leading, spacing: 14) {
+      HStack(spacing: 8) {
+        HStack(spacing: 8) { Text("Columns"); SpinBox(value: 5).frame(width: 56); Text("Rows"); SpinBox(value: 3).frame(width: 56) }.id("E1")
+        Callout(1)
+      }
+      HStack(spacing: 8) { HStack(spacing: 8) { Text("Method"); Text("Touch off by hand").bold() }.id("E2").ref("F-CAM-6.AC5"); Callout(2) }
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 10) {
+          Text("Move to point 12. Lower the bit until it just touches the copper. Type the Z you read.")
+          HStack(spacing: 8) { Text("Point 12"); LineEdit("0.06 mm").state(.focused).frame(width: 90); PushButton("Next point", default: true) }
+        }
+        .padding(10).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.blue).cornerRadius(3).id("E4")
+        Callout(4)
+      }
+      Divider()
+      StateCaption(text: "On a machine with a probe, the method is Probe and the steps are:")
+      HStack(alignment: .top, spacing: 8) {
+        VStack(alignment: .leading, spacing: 8) {
+          HStack(spacing: 8) { Text("1"); PushButton("Save probe file") }
+          HStack(spacing: 8) { Text("2"); Text("Run it") }
+          HStack(spacing: 8) { Text("3"); PushButton("Load results") }
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E3")
+        Callout(3)
+      }
+    }
+    .frame(width: 320)
+  }
+  HStack(spacing: 8) { PushButton("Turn off height map"); Spacer() }
+}
+.padding(16)
```
