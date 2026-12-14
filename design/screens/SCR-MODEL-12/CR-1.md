---
id: SCR-MODEL-12.CR-1
target: SCR-MODEL-12
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 892dc742d079
to: 031a50ce9f34
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/lip.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 48" width="72" height="48" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="72" height="48" fill="#fff"/><path d="M22 42L22 6L27 6L46 24L46 36L40 42z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.4"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,50 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/model"
+@Screen(title: "bit-bins — HackCAD", id: "SCR-MODEL-12", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "8 edges selected", hint: "") tools: {
+  PrintTools(active: "Edge profile")
+} left: {
+  LeftPanel {
+    TreeWidgetItem("Baseplate") { ProcessChip(process: "print") }
+    TreeWidgetItem("Bin", expanded: true) {
+      TreeWidgetItem("Bin body") { ProcessChip(process: "print", on: true) }.selected()
+      TreeWidgetItem("Sketch: edge profile")
+    }
+  }
+} viewport: {
+  Viewport(picture: "SCR-MODEL-12/viewport.svg", cube: "shared/cube-iso.svg")
+} right: {
+  Label("Edge profile").bold().padding(.horizontal, 6)
+  VBoxLayout(spacing: 11) {
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 6) { Text("Profile:"); Callout(1) }
+      HStack(spacing: 6) {
+        VStack(spacing: 3) { Image("SCR-MODEL-12/lip.svg").resizable().frame(width: 72, height: 48).border(.blue, width: 2); Text("Edge sketch").font(.caption).bold() }
+        VStack(spacing: 3) { Image("SCR-MODEL-12/round.svg").resizable().frame(width: 72, height: 48).border(.separator); Text("Roundover").font(.caption) }
+        VStack(spacing: 3) { Image("SCR-MODEL-12/ogee.svg").resizable().frame(width: 72, height: 48).border(.separator); Text("Ogee").font(.caption) }
+      }
+      PushButton("Sketch a new one")
+    }
+    .id("E1")
+    FormLayout { FormRow("Edges:") { LineEdit("8 edges", clearButtonEnabled: true); Callout(2) }.id("E2") }
+    VStack(alignment: .leading, spacing: 5) {
+      HStack(spacing: 6) { Text("Operation:"); Callout(3) }
+      SegmentedControl(items: ["Cut", "Join", "New body"], selection: "Join")
+    }
+    .id("E3")
+    FormLayout { FormRow("Fit:") { ComboBox(items: ["None", "Clearance", "Running", "Slip", "Press"], currentText: "None"); Callout(4) }.id("E4") }
+    HStack(spacing: 6) {
+      HStack(spacing: 6) { PushButton("Upside down", checked: true); PushButton("Other side") }.id("E5")
+      Callout(5)
+    }
+    FormLayout { FormRow("Inset:") { LineEdit("0 mm").state(.focused); Callout(6) }.id("E6") }
+    Spacer()
+    OkCancel()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Foot"); Step(label: "Pattern 2"); Step(label: "Extrude 1"); Step(label: "Shell 1"); Step(label: "Edge profile 2 · preview", state: "active")
+  RollbackBar()
+}
--- /dev/null
+++ b/ogee.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 48" width="72" height="48" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="72" height="48" fill="#fff"/><path d="M14 42L14 10L22 10L22 10L24.4 10.2L26.8 10.8L29 11.9L31 13.3L32.7 15L34.1 17L35.2 19.2L35.8 21.6L36 24L36 24L36.2 26.4L36.8 28.8L37.9 31L39.3 33L41 34.7L43 36.1L45.2 37.2L47.6 37.8L50 38L56 38L56 42z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.4"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/round.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 72 48" width="72" height="48" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="72" height="48" fill="#fff"/><path d="M16 42L16 8L26 8L30.5 8.4L34.9 9.6L39 11.5L42.7 14.1L45.9 17.3L48.5 21L50.4 25.1L51.6 29.5L52 34L52 42z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.4"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M93.5 349.4L97 353.6L97 231.3L93.5 227z" fill="#97bde7" stroke="#97bde7"/><path d="M93.5 349.4L97 353.6M97 231.3L93.5 227M93.5 349.4L93.5 227" fill="none" stroke="#6b7278"/><path d="M97 353.6L103.7 356.9L103.7 234.5L97 231.3z" fill="#95bbe4" stroke="#95bbe4"/><path d="M97 353.6L103.7 356.9M103.7 234.5L97 231.3" fill="none" stroke="#6b7278"/><path d="M681.7 398.7L681.9 394.1L681.9 271.8L681.7 276.3z" fill="#6d88a6" stroke="#6d88a6"/><path d="M681.7 398.7L681.9 394.1M681.9 271.8L681.7 276.3M681.9 394.1L681.9 271.8" fill="none" stroke="#6b7278"/><path d="M677.8 402.8L681.7 398.7L681.7 276.3L677.8 280.4z" fill="#6d88a6" stroke="#6d88a6"/><path d="M677.8 402.8L681.7 398.7M681.7 276.3L677.8 280.4" fill="none" stroke="#6b7278"/><path d="M103.7 356.9L514.6 492L514.6 369.6L103.7 234.5z" fill="#93b8e0" stroke="#93b8e0"/><path d="M103.7 356.9L514.6 492M514.6 369.6L103.7 234.5" fill="none" stroke="#6b7278"/><path d="M549.1 489.1L677.8 402.8L677.8 280.4L549.1 366.7z" fill="#6f8aa9" stroke="#6f8aa9"/><path d="M549.1 489.1L677.8 402.8M677.8 280.4L549.1 366.7" fill="none" stroke="#6b7278"/><path d="M542.1 492.3L549.1 489.1L549.1 366.7L542.1 369.9z" fill="#7390b0" stroke="#7390b0"/><path d="M542.1 492.3L549.1 489.1M549.1 366.7L542.1 369.9" fill="none" stroke="#6b7278"/><path d="M514.6 492L523.4 493.8L523.4 371.4L514.6 369.6z" fill="#90b4dc" stroke="#90b4dc"/><path d="M514.6 492L523.4 493.8M523.4 371.4L514.6 369.6" fill="none" stroke="#6b7278"/><path d="M533.1 493.9L542.1 492.3L542.1 369.9L533.1 371.5z" fill="#7d9dbf" stroke="#7d9dbf"/><path d="M533.1 493.9L542.1 492.3M542.1 369.9L533.1 371.5" fill="none" stroke="#6b7278"/><path d="M523.4 493.8L533.1 493.9L533.1 371.5L523.4 371.4z" fill="#87a9cf" stroke="#87a9cf"/><path d="M523.4 493.8L533.1 493.9M533.1 371.5L523.4 371.4" fill="none" stroke="#6b7278"/><path d="M514.6 369.6L523.4 371.4L533.1 371.5L542.1 369.9L549.1 366.7L677.8 280.4L681.7 276.3L681.9 271.8L678.4 267.5L671.7 264.3L260.8 129.2L252 127.4L242.3 127.3L233.3 128.9L226.3 132L97.6 218.3L93.7 222.5L93.5 227L97 231.3L103.7 234.5z" fill="#9cc3ed" stroke="#6b7278"/><clipPath id="c1"><path d="M518.9 366.5L525 367.7L531.7 367.8L537.9 366.7L542.8 364.5L671.1 278.4L673.8 275.6L673.9 272.4L671.5 269.5L666.9 267.2L256.5 132.3L250.4 131.1L243.7 131L237.5 132.1L232.6 134.3L104.3 220.4L101.6 223.2L101.5 226.4L103.9 229.3L108.5 231.6z"/></clipPath><g clip-path="url(#c1)"><path d="M518.9 366.5L525 367.7L531.7 367.8L537.9 366.7L542.8 364.5L671.1 278.4L673.8 275.6L673.9 272.4L671.5 269.5L666.9 267.2L256.5 132.3L250.4 131.1L243.7 131L237.5 132.1L232.6 134.3L104.3 220.4L101.6 223.2L101.5 226.4L103.9 229.3L108.5 231.6z" fill="#617994"/><path d="M518.9 481.8L525 483.1L531.7 483.2L537.9 482L542.8 479.9L671.1 393.8L673.8 390.9L673.9 387.8L671.5 384.9L666.9 382.6L256.5 247.7L250.4 246.4L243.7 246.4L237.5 247.5L232.6 249.7L104.3 335.7L101.6 338.6L101.5 341.8L103.9 344.7L108.5 347z" fill="#7d9cbe" stroke="#6b7278"/><path d="M250.4 131.1L243.7 131L243.7 246.4L250.4 246.4z" fill="#728eae" stroke="#728eae"/><path d="M243.7 131L237.5 132.1L237.5 247.5L243.7 246.4z" fill="#6984a1" stroke="#6984a1"/><path d="M256.5 132.3L250.4 131.1L250.4 246.4L256.5 247.7z" fill="#7997b8" stroke="#7997b8"/><path d="M237.5 132.1L232.6 134.3L232.6 249.7L237.5 247.5z" fill="#617994" stroke="#617994"/><path d="M232.6 134.3L104.3 220.4L104.3 335.7L232.6 249.7z" fill="#5d748e" stroke="#5d748e"/><path d="M104.3 220.4L104.3 335.7" fill="none" stroke="#6b7278"/><path d="M666.9 267.2L256.5 132.3L256.5 247.7L666.9 382.6z" fill="#7c9abd" stroke="#7c9abd"/><path d="M256.5 132.3L256.5 247.7" fill="none" stroke="#6b7278"/><path d="M104.3 220.4L101.6 223.2L101.6 338.6L104.3 335.7z" fill="#5b728b" stroke="#5b728b"/><path d="M101.6 223.2L101.5 226.4L101.5 341.8L101.6 338.6z" fill="#5b728b" stroke="#5b728b"/><path d="M671.5 269.5L666.9 267.2L666.9 382.6L671.5 384.9z" fill="#7e9dc0" stroke="#7e9dc0"/><path d="M673.9 272.4L671.5 269.5L671.5 384.9L673.9 387.8z" fill="#7f9fc2" stroke="#7f9fc2"/></g><path d="M518.9 366.5L525 367.7L531.7 367.8L537.9 366.7L542.8 364.5L671.1 278.4L673.8 275.6L673.9 272.4L671.5 269.5L666.9 267.2L256.5 132.3L250.4 131.1L243.7 131L237.5 132.1L232.6 134.3L104.3 220.4L101.6 223.2L101.5 226.4L103.9 229.3L108.5 231.6z" fill="none" stroke="#6b7278"/><path d="M93.5 227L97 231.3L97 205.6L93.5 201.4z" fill="#89b3e5" fill-opacity="0.45"/><path d="M93.5 227L97 231.3M97 205.6L93.5 201.4M93.5 227L93.5 201.4" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="7 4"/><path d="M97 231.3L103.7 234.5L103.7 208.9L97 205.6z" fill="#87b1e2" fill-opacity="0.45"/><path d="M97 231.3L103.7 234.5M103.7 208.9L97 205.6" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="7 4"/><path d="M681.7 276.3L681.9 271.8L681.9 246.1L681.7 250.7z" fill="#6281a4" fill-opacity="0.45"/><path d="M681.7 276.3L681.9 271.8M681.9 246.1L681.7 250.7M681.9 271.8L681.9 246.1" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="7 4"/><path d="M677.8 280.4L681.7 276.3L681.7 250.7L677.8 254.8z" fill="#6281a4" fill-opacity="0.45"/><path d="M677.8 280.4L681.7 276.3M681.7 250.7L677.8 254.8" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="7 4"/><path d="M103.7 234.5L514.6 369.6L514.6 344L103.7 208.9z" fill="#85aedf" fill-opacity="0.45"/><path d="M103.7 234.5L514.6 369.6M514.6 344L103.7 208.9" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="7 4"/><path d="M549.1 366.7L677.8 280.4L677.8 254.8L549.1 341.1z" fill="#6483a7" fill-opacity="0.45"/><path d="M549.1 366.7L677.8 280.4M677.8 254.8L549.1 341.1" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="7 4"/><path d="M542.1 369.9L549.1 366.7L549.1 341.1L542.1 344.2z" fill="#6889ae" fill-opacity="0.45"/><path d="M542.1 369.9L549.1 366.7M549.1 341.1L542.1 344.2" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="7 4"/><path d="M514.6 369.6L523.4 371.4L523.4 345.8L514.6 344z" fill="#82abda" fill-opacity="0.45"/><path d="M514.6 369.6L523.4 371.4M523.4 345.8L514.6 344" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="7 4"/><path d="M533.1 371.5L542.1 369.9L542.1 344.2L533.1 345.9z" fill="#7195be" fill-opacity="0.45"/><path d="M533.1 371.5L542.1 369.9M542.1 344.2L533.1 345.9" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="7 4"/><path d="M523.4 371.4L533.1 371.5L533.1 345.9L523.4 345.8z" fill="#7aa1cd" fill-opacity="0.45"/><path d="M523.4 371.4L533.1 371.5M533.1 345.9L523.4 345.8" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="7 4"/><path d="M514.6 344L523.4 345.8L533.1 345.9L542.1 344.2L549.1 341.1L677.8 254.8L681.7 250.7L681.9 246.1L678.4 241.9L671.7 238.6L260.8 103.6L252 101.7L242.3 101.6L233.3 103.3L226.3 106.4L97.6 192.7L93.7 196.9L93.5 201.4L97 205.6L103.7 208.9z" fill="#8db9eb" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="7 4" fill-opacity="0.45"/><path d="M522 336.6L525.8 337.3L529.9 337.4L533.7 336.7L536.7 335.3L662 251.3L663.7 249.6L663.8 247.6L662.3 245.8L659.4 244.4L253.4 111L249.6 110.2L245.5 110.1L241.7 110.8L238.7 112.2L113.4 196.2L111.7 198L111.6 199.9L113.1 201.7L116 203.1z" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-dasharray="7 4"/><path d="M514.6 369.6L523.4 371.4L533.1 371.5L542.1 369.9L549.1 366.7L677.8 280.4L681.7 276.3L681.9 271.8L678.4 267.5L671.7 264.3L260.8 129.2L252 127.4L242.3 127.3L233.3 128.9L226.3 132L97.6 218.3L93.7 222.5L93.5 227L97 231.3L103.7 234.5z" fill="none" stroke="#1f6fd0" stroke-width="2.6"/><path d="M610.6 313.8L750 458" fill="none" stroke="#444" stroke-width="1"/><rect x="670" y="460" width="200" height="176" rx="5" fill="#fff" stroke="#b9bec4"/><path d="M720 608L720 499.3L735.6 499.3L785 546.2L785 590.7L766.8 608z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2"/><path d="M720 608L720 630L751 630L751 608z" fill="#9cc3ee" stroke="#6b7278"/><rect x="790.9" y="536" width="54.1" height="21" rx="3" fill="#fff"/><text x="818" y="550" font-size="13" fill="#222" text-anchor="middle">4.4 mm</text><text x="818" y="624" font-size="13" fill="#222" text-anchor="middle">wall</text></svg>
\ No newline at end of file
```
