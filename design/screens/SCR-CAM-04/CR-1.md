---
id: SCR-CAM-04.CR-1
target: SCR-CAM-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 621fccc499ae
to: e17630a378af
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/flip.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 450 176" width="450" height="176" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="450" height="176" fill="#fff"/><path d="M9.5 96L104.1 150.6L104.1 145.9L9.5 91.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M104.1 150.6L171.6 111.6L171.6 106.9L104.1 145.9z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M9.5 91.3L104.1 145.9L171.6 106.9L77 52.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M23.5 96.8L27.1 98.9L90.1 62.5L86.5 60.4z" fill="none" stroke="#000" stroke-width="0.8"/><path d="M91 135.8L94.6 137.9L157.7 101.5L154 99.4z" fill="none" stroke="#000" stroke-width="0.8"/><path d="M89.4 103.7L90.5 102.8L90.8 101.7L90.5 100.7L89.4 99.8L87.9 99.2L86.1 99L84.2 99.2L82.7 99.8L81.6 100.7L81.3 101.7L81.6 102.8L82.7 103.7L84.2 104.3L86.1 104.5L87.9 104.3z" fill="#000" stroke="#000" stroke-width="1"/><text x="42.8" y="141.3" text-anchor="middle" font-size="12" fill="#000" font-weight="700">Front edge</text><text x="154.3" y="71.6" text-anchor="middle" font-size="12" fill="#000">Back edge</text><circle cx="44.4" cy="72.5" r="3" fill="#000"/><circle cx="136.7" cy="125.8" r="3" fill="#000"/><path d="M196 62q20-26 42 0" fill="none" stroke="#000" stroke-width="3"/><path d="M243 70l-13-7 11-8z"/><path d="M253.5 96L348.1 150.6L348.1 145.9L253.5 91.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M348.1 150.6L415.6 111.6L415.6 106.9L348.1 145.9z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M253.5 91.3L348.1 145.9L415.6 106.9L321 52.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M354.8 105.6L357.9 103.4L360.1 100.8L361.2 98L361.2 95.1L360.1 92.3L357.9 89.7L354.8 87.4L350.9 85.6L346.4 84.4L341.6 83.7L336.6 83.7L331.7 84.4L327.2 85.6L323.3 87.4L320.2 89.7L318 92.3L316.9 95.1L316.9 98L318 100.8L320.2 103.4L323.3 105.6L327.2 107.4L331.7 108.7L336.6 109.3L341.6 109.3L346.4 108.7L350.9 107.4z" fill="none" stroke="#000" stroke-width="1"/><path d="M342.4 98.5L343.5 97.6L343.8 96.5L343.5 95.5L342.4 94.6L340.9 94L339.1 93.8L337.2 94L335.7 94.6L334.6 95.5L334.3 96.5L334.6 97.6L335.7 98.5L337.2 99.1L339.1 99.3L340.9 99.1z" fill="#000" stroke="#000" stroke-width="1"/><text x="286.8" y="141.3" text-anchor="middle" font-size="12" fill="#000">Back edge</text><text x="398.3" y="71.6" text-anchor="middle" font-size="12" fill="#000" font-weight="700">Front edge</text><circle cx="288.4" cy="72.5" r="3" fill="#000"/><circle cx="380.7" cy="125.8" r="3" fill="#000"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,84 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/cam"
+@Screen(title: "Setup sheet", id: "SCR-CAM-04", device: .fit)
+
+HStack(alignment: .top, spacing: 20) {
+  VStack(alignment: .leading, spacing: 20) {
+    HStack(alignment: .top, spacing: 8) {
+      VStack(alignment: .leading, spacing: 4) {
+        HStack { Text("Setup sheet · router-table-top").font(.title2).bold(); Spacer(); Text("DRY RUN").font(.largeTitle).bold() }
+        Text("Shapeoko 3 XL · 14 Dec 2026 · Member: ____________________")
+        Text("Files: router-table-top_A.nc and router-table-top_B.nc")
+      }
+      .frame(maxWidth: .infinity).id("E1")
+      Callout(1)
+    }
+    Divider()
+    HStack(alignment: .top, spacing: 18) {
+      VStack(alignment: .leading, spacing: 6) {
+        HStack(spacing: 6) { Text("Zero: top, front-left corner").bold(); Callout(2) }
+        VStack(alignment: .leading, spacing: 4) {
+          Image("SCR-CAM-04/zero.svg").resizable().frame(width: 330, height: 240)
+          Text("Clear space needed from zero: X 21 in, Y 15 in, Z 2 in")
+        }
+        .id("E2").ref("F-CAM-5.AC6")
+      }
+      VStack(alignment: .leading, spacing: 6) {
+        HStack(spacing: 6) { Text("Steps").bold(); Callout(3) }
+        VStack(alignment: .leading, spacing: 9) {
+          Text("1  Fix the blank to the spoilboard, outside the part outline")
+          Text("2  Fit the first bit: T3, 1/8 in flat")
+          Text("3  Touch off at zero")
+          Text("4  Run file A. Change the bit at each pause")
+          Text("5  Flip the blank as shown below")
+          Text("6  Fit the bit T1 and touch off Z on the new top")
+          Text("7  Run file B")
+        }
+        .id("E3")
+      }
+    }
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 6) { Text("Step 5: flip").bold(); Callout(4) }
+      HStack(alignment: .center, spacing: 18) {
+        Image("SCR-CAM-04/flip.svg").resizable().frame(width: 400, height: 156)
+        Text("Turn the blank over so that the front edge goes to the back. Put it on the two pins.").font(.title3).bold().frame(width: 270)
+      }
+      .id("E4").ref("F-CAM-1.AC5")
+    }
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 6) { Text("Bits").bold(); Callout(5) }
+      VStack(alignment: .leading, spacing: 4) {
+        HStack { Text("Number").frame(width: 70, alignment: .leading); Text("Shop name").frame(width: 190, alignment: .leading); Text("Drawer").frame(width: 80, alignment: .leading); Text("Spindle speed").frame(width: 130, alignment: .leading); Text("Out of the collet").frame(width: 130, alignment: .leading) }.bold()
+        Divider()
+        ForEach([("T1", "1/4 in flat upcut", "B3", "18,000 rpm", "1 in"), ("T2", "60° V-bit", "A1", "18,000 rpm", "3/4 in"), ("T3", "1/8 in flat", "B1", "18,000 rpm", "7/8 in"), ("T5", "90° V-bit", "A2", "16,000 rpm", "3/4 in")]) { n, s, d, r, o in
+          HStack { Text(n).frame(width: 70, alignment: .leading); Text(s).frame(width: 190, alignment: .leading); Text(d).frame(width: 80, alignment: .leading); Text(r).frame(width: 130, alignment: .leading); Text(o).frame(width: 130, alignment: .leading) }
+        }
+      }
+      .id("E5")
+    }
+    HStack(alignment: .top, spacing: 8) {
+      VStack(alignment: .leading, spacing: 5) {
+        Text("Safety check").bold()
+        HStack(alignment: .top, spacing: 24) {
+          VStack(alignment: .leading, spacing: 5) { Text("☐ Eye and ear protection on"); Text("☐ Clamps clear of the path"); Text("☐ Emergency stop within reach") }
+          VStack(alignment: .leading, spacing: 5) { Text("☐ Someone else present for a first run"); Text("☐ Spindle switched off by hand") }
+        }
+      }
+      .padding(10).frame(maxWidth: .infinity, alignment: .leading).border(.black, width: 2).id("E6")
+      Callout(6)
+    }
+  }
+  .padding(34).frame(width: 816, height: 1056, alignment: .top).foregroundStyle(.black).background(.white).border(.separator)
+  VStack(alignment: .leading, spacing: 10) {
+    HStack(spacing: 6) { Text("Setup sheet").bold(); Callout(7) }
+    VStack(alignment: .leading, spacing: 10) {
+      FormLayout { FormRow("Paper:") { ComboBox(items: ["Letter", "A4"], currentText: "Letter") } }
+      Text("One page").foregroundStyle(.secondary)
+      PushButton("Print", default: true)
+    }
+    .id("E7")
+  }
+  .frame(width: 190)
+}
+.padding(20)
--- /dev/null
+++ b/zero.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 360 262" width="360" height="262" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="360" height="262" fill="#fff"/><path d="M39.3 231L320.7 231L320.7 30L39.3 30z" fill="none" stroke="#000" stroke-width="2"/><path d="M46 224.3L314 224.3L314 36.7L46 36.7z" fill="none" stroke="#000" stroke-width="1" stroke-dasharray="5 3"/><path d="M74.5 224.3L74.5 36.7L84.5 36.7L84.5 224.3z" fill="none" stroke="#000" stroke-width="0.8"/><path d="M275.5 224.3L275.5 36.7L285.5 36.7L285.5 224.3z" fill="none" stroke="#000" stroke-width="0.8"/><circle cx="180" cy="143.9" r="10" fill="none" stroke="#000"/><circle cx="42.6" cy="130.5" r="3.6" fill="#000"/><circle cx="317.4" cy="130.5" r="3.6" fill="#000"/><circle cx="39.3" cy="231" r="9" fill="#fff" stroke="#000" stroke-width="2"/><path d="M25.3 231h28M39.3 217v28" stroke="#000" stroke-width="1.6"/><text x="51.3" y="255" text-anchor="start" font-size="14" fill="#000" font-weight="700">Zero</text><text x="180" y="20" text-anchor="middle" font-size="12" fill="#000">Back</text><text x="180" y="251" text-anchor="middle" font-size="12" fill="#000" font-weight="700">Front</text><text x="28" y="130.5" text-anchor="middle" font-size="12" fill="#000" transform="rotate(-90 28 130.5)">Left</text><text x="338.7" y="130.5" text-anchor="middle" font-size="12" fill="#000" transform="rotate(-90 338.7 130.5)">Right</text><text x="188" y="95.7" text-anchor="middle" font-size="12" fill="#000">21 × 15 in, 3/4 in MDF</text></svg>
\ No newline at end of file
```
