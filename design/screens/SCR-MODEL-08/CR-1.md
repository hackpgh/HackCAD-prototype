---
id: SCR-MODEL-08.CR-1
target: SCR-MODEL-08
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: b58c19cd7b19
to: 0fcc8e6e395a
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/bore.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 36 24" width="36" height="24" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><path d="M1 4L35 4L35 21L1 21z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1"/><path d="M9 4L27 4L27 10L22 10L22 21L14 21L14 10L9 10z" fill="#fff" stroke="#6b7278" stroke-width="1"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/insert.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 36 24" width="36" height="24" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><path d="M1 4L35 4L35 21L1 21z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1"/><path d="M12 4L24 4L24 19L12 19z" fill="#fff" stroke="#6b7278" stroke-width="1"/><path d="M12 4h3v12h-3zM21 4h3v12h-3z" fill="#c9a24a" stroke="#6b7278"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,88 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/model"
+@Screen(title: "Hole", id: "SCR-MODEL-08", device: .fit, chrome: "none")
+
+WindowWithStates(title: "cam-slider — HackCAD") window: {
+  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Top face", hint: "Click a face, a sketch point or a round edge") tools: {
+    PrintTools(active: "Hole")
+  } left: {
+    LeftPanel(shelves: ["Hardware", "Printer parts", "Motion"]) {
+      TreeWidgetItem("Rail · 2040 × rail_len") { ProcessChip(process: "cut") }
+      TreeWidgetItem("Motor end plate") { ProcessChip(process: "print") }
+      TreeWidgetItem("Idler end plate") { ProcessChip(process: "print") }
+      TreeWidgetItem("Carriage") { ProcessChip(process: "print", on: true) }.selected()
+    }
+  } viewport: {
+    Viewport(picture: "SCR-MODEL-08/viewport.svg", cube: "shared/cube-iso.svg")
+  } right: {
+    Label("Hole").bold().padding(.horizontal, 6)
+    VBoxLayout(spacing: 7) {
+      HStack(alignment: .top, spacing: 4) {
+        VStack(alignment: .leading, spacing: 3) {
+          PictureChoice(picture: "SCR-MODEL-08/simple.svg", name: "Simple")
+          PictureChoice(picture: "SCR-MODEL-08/bore.svg", name: "Counterbore")
+          PictureChoice(picture: "SCR-MODEL-08/sink.svg", name: "Countersink")
+          PictureChoice(picture: "SCR-MODEL-08/tapped.svg", name: "Tapped")
+          PictureChoice(picture: "SCR-MODEL-08/insert.svg", name: "Heat-set insert")
+          PictureChoice(picture: "SCR-MODEL-08/slot.svg", name: "Slot", checked: true)
+        }
+        .id("E1")
+        Callout(1)
+      }
+      FormLayout {
+        FormRow("Screw:") { ComboBox(items: ["M3", "M4", "M5", "Custom"], currentText: "M3", editable: true); Callout(2) }.id("E2")
+      }
+      HStack(spacing: 6) {
+        FormLayout {
+          FormRow("Diameter:") { LineEdit("3.4 mm").disabled() }
+          FormRow("Head:") { LineEdit("5.5 mm").disabled() }
+          FormRow("Depth of head:") { LineEdit("3 mm").disabled() }
+        }
+        .id("E3")
+        Callout(3)
+      }
+      FormLayout { FormRow("Depth:") { ComboBox(items: ["Through", "Value"], currentText: "Through"); Callout(4) }.id("E4") }
+      HStack(spacing: 6) {
+        FormLayout {
+          FormRow("Position X:") { LineEdit("70 mm").state(.focused) }
+          FormRow("Position Y:") { LineEdit("40 mm") }
+        }
+        .id("E5")
+        Callout(5)
+      }
+      HStack(spacing: 6) {
+        FormLayout {
+          FormRow("Length (±):") { LineEdit("1.5 mm") }
+          FormRow("Direction:") { LineEdit("Along X") }
+        }
+        .id("E7")
+        Callout(7)
+      }
+      VStack(alignment: .leading, spacing: 4) {
+        HStack(spacing: 6) { Text("Pattern from a part:"); Callout(8) }
+        LineEdit("NEMA 17 · 4 holes", clearButtonEnabled: true)
+      }
+      .id("E8")
+      Spacer()
+      OkCancel()
+    }
+    .padding(6).frame(maxHeight: .infinity)
+  } history: {
+    Step(label: "Sketch: carriage"); Step(label: "Extrude 2"); Step(label: "Holes: wheels"); Step(label: "Hole 2 · preview", state: "active")
+    RollbackBar()
+  }
+} states: {
+  StatePanel(caption: "Type Tapped: the Thread field appears", width: 640) {
+    HStack(alignment: .top, spacing: 14) {
+      Image("SCR-MODEL-08/tapped-big.svg").resizable().frame(width: 300, height: 150)
+      FormLayout {
+        FormRow("Type:") { ComboBox(items: ["Tapped"], currentText: "Tapped") }
+        FormRow("Screw:") { ComboBox(items: ["M5"], currentText: "M5") }
+        FormRow("Depth:") { LineEdit("10 mm") }
+        FormRow("Thread:") { ComboBox(items: ["Shown only", "Modelled"], currentText: "Shown only"); Callout(6) }.id("E6")
+      }
+      .frame(width: 290)
+    }
+  }
+}
--- /dev/null
+++ b/simple.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 36 24" width="36" height="24" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><path d="M1 4L35 4L35 21L1 21z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1"/><path d="M14 4L22 4L22 21L14 21z" fill="#fff" stroke="#6b7278" stroke-width="1"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/sink.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 36 24" width="36" height="24" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><path d="M1 4L35 4L35 21L1 21z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1"/><path d="M9 4L27 4L22 10L22 21L14 21L14 10z" fill="#fff" stroke="#6b7278" stroke-width="1"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/slot.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 36 24" width="36" height="24" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><path d="M1 4L35 4L35 21L1 21z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1"/><path d="M7 4L29 4L29 21L7 21z" fill="#fff" stroke="#6b7278" stroke-width="1"/><path d="M11 12.5h14M13 10l-3 2.5 3 2.5M23 10l3 2.5-3 2.5" stroke="#1f6fd0" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/tapped-big.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 300 150" width="300" height="150" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="300" height="150" fill="#f7f8fa"/><path d="M20 34L280 34L280 138L20 138z" fill="#d4d9de" stroke="#6b7278"/><path d="M128 34L172 34L172 104L150 118L128 104z" fill="#fff" stroke="#6b7278"/><path d="M124 42L176 46" fill="none" stroke="#6b7278" stroke-width="1.2"/><path d="M124 50L176 54" fill="none" stroke="#6b7278" stroke-width="1.2"/><path d="M124 58L176 62" fill="none" stroke="#6b7278" stroke-width="1.2"/><path d="M124 66L176 70" fill="none" stroke="#6b7278" stroke-width="1.2"/><path d="M124 74L176 78" fill="none" stroke="#6b7278" stroke-width="1.2"/><path d="M124 82L176 86" fill="none" stroke="#6b7278" stroke-width="1.2"/><path d="M124 90L176 94" fill="none" stroke="#6b7278" stroke-width="1.2"/><path d="M124 98L176 102" fill="none" stroke="#6b7278" stroke-width="1.2"/><path d="M200 34L200 104M205 34L195 34M205 104L195 104" stroke="#444" fill="none"/><rect x="206.4" y="60" width="47.1" height="21" rx="3" fill="#fff"/><text x="230" y="74" font-size="13" fill="#222" text-anchor="middle">10 mm</text><text x="150" y="24" font-size="13" fill="#222" text-anchor="middle" font-weight="700">M5</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/tapped.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 36 24" width="36" height="24" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><path d="M1 4L35 4L35 21L1 21z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1"/><path d="M14 4L22 4L22 18L18 21L14 18z" fill="#fff" stroke="#6b7278" stroke-width="1"/><path d="M12 7l12 3M12 11l12 3M12 15l12 3" stroke="#6b7278" stroke-width="1.2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M130 281.3L122.6 286.3L791.9 506.3L799.3 501.3z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M130 281.3L122.6 286.3M791.9 506.3L799.3 501.3M130 281.3L799.3 501.3M122.6 286.3L791.9 506.3" fill="none" stroke="#6b7278"/><path d="M112.8 300.5L112.8 306.2L782 526.2L782 520.5z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M112.8 300.5L112.8 306.2M782 526.2L782 520.5M112.8 300.5L782 520.5M112.8 306.2L782 526.2" fill="none" stroke="#6b7278"/><path d="M130 243.3L122.6 248.3L791.9 468.3L799.3 463.3z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M130 243.3L122.6 248.3M791.9 468.3L799.3 463.3M130 243.3L799.3 463.3M122.6 248.3L791.9 468.3" fill="none" stroke="#6b7278"/><path d="M130 218.7L112.8 230.2L782 450.2L799.3 438.7z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M130 218.7L112.8 230.2M782 450.2L799.3 438.7M130 218.7L799.3 438.7M112.8 230.2L782 450.2" fill="none" stroke="#6b7278"/><path d="M112.8 230.2L112.8 235.9L782 455.9L782 450.2z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M112.8 230.2L112.8 235.9M782 455.9L782 450.2M112.8 230.2L782 450.2M112.8 235.9L782 455.9" fill="none" stroke="#6b7278"/><path d="M88.1 298L88.1 309.4L757.4 529.4L757.4 518z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M88.1 298L88.1 309.4M757.4 529.4L757.4 518M88.1 298L757.4 518M88.1 309.4L757.4 529.4" fill="none" stroke="#6b7278"/><path d="M88.1 309.4L80.7 314.4L750 534.4L757.4 529.4z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M88.1 309.4L80.7 314.4M750 534.4L757.4 529.4M88.1 309.4L757.4 529.4M80.7 314.4L750 534.4" fill="none" stroke="#6b7278"/><path d="M80.7 314.4L80.7 327.7L750 547.7L750 534.4z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M80.7 314.4L80.7 327.7M750 547.7L750 534.4M80.7 314.4L750 534.4M80.7 327.7L750 547.7" fill="none" stroke="#6b7278"/><path d="M112.8 235.9L98 245.8L767.2 465.8L782 455.9z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M112.8 235.9L98 245.8M767.2 465.8L782 455.9M112.8 235.9L782 455.9M98 245.8L767.2 465.8" fill="none" stroke="#6b7278"/><path d="M80.7 276.4L80.7 303L750 523L750 496.4z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M80.7 276.4L80.7 303M750 523L750 496.4M80.7 276.4L750 496.4M80.7 303L750 523" fill="none" stroke="#6b7278"/><path d="M88.1 260.1L88.1 271.4L757.4 491.4L757.4 480.1z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M88.1 260.1L88.1 271.4M757.4 491.4L757.4 480.1M88.1 260.1L757.4 480.1M88.1 271.4L757.4 491.4" fill="none" stroke="#6b7278"/><path d="M88.1 271.4L80.7 276.4L750 496.4L757.4 491.4z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M88.1 271.4L80.7 276.4M750 496.4L757.4 491.4M88.1 271.4L757.4 491.4M80.7 276.4L750 496.4" fill="none" stroke="#6b7278"/><path d="M98 240.1L80.7 251.7L750 471.7L767.2 460.1z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M98 240.1L80.7 251.7M750 471.7L767.2 460.1M98 240.1L767.2 460.1M80.7 251.7L750 471.7" fill="none" stroke="#6b7278"/><path d="M80.7 251.7L80.7 265L750 485L750 471.7z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M80.7 251.7L80.7 265M750 485L750 471.7M80.7 251.7L750 471.7M80.7 265L750 485" fill="none" stroke="#6b7278"/><path d="M750 547.7L767.2 536.1L767.2 530.4L782 520.5L782 526.2L799.3 514.6L799.3 501.3L791.9 506.3L791.9 494.9L799.3 489.9L799.3 463.3L791.9 468.3L791.9 456.9L799.3 451.9L799.3 438.7L782 450.2L782 455.9L767.2 465.8L767.2 460.1L750 471.7L750 485L757.4 480.1L757.4 491.4L750 496.4L750 523L757.4 518L757.4 529.4L750 534.4z" fill="#969a9d" stroke="#6b7278"/><path d="M767.4 326L768.3 322.9L768.3 300.1L767.4 303.2z" fill="#6d88a6" stroke="#6d88a6"/><path d="M767.4 326L768.3 322.9M768.3 300.1L767.4 303.2M768.3 322.9L768.3 300.1" fill="none" stroke="#6b7278"/><path d="M764.4 328.8L767.4 326L767.4 303.2L764.4 306z" fill="#6d88a6" stroke="#6d88a6"/><path d="M764.4 328.8L767.4 326M767.4 303.2L764.4 306" fill="none" stroke="#6b7278"/><path d="M114.1 381.1L115.3 384.2L115.3 361.4L114.1 358.3z" fill="#97bce6" stroke="#97bce6"/><path d="M114.1 381.1L115.3 384.2M115.3 361.4L114.1 358.3M114.1 381.1L114.1 358.3" fill="none" stroke="#6b7278"/><path d="M115.3 384.2L118.5 386.9L118.5 364.2L115.3 361.4z" fill="#97bde7" stroke="#97bde7"/><path d="M115.3 384.2L118.5 386.9M118.5 364.2L115.3 361.4" fill="none" stroke="#6b7278"/><path d="M118.5 386.9L123.3 389.1L123.3 366.4L118.5 364.2z" fill="#95bae3" stroke="#95bae3"/><path d="M118.5 386.9L123.3 389.1M123.3 366.4L118.5 364.2" fill="none" stroke="#6b7278"/><path d="M505.5 502.5L764.4 328.8L764.4 306L505.5 479.7z" fill="#6f8aa9" stroke="#6f8aa9"/><path d="M505.5 502.5L764.4 328.8M764.4 306L505.5 479.7" fill="none" stroke="#6b7278"/><path d="M123.3 389.1L475.5 504.9L475.5 482.2L123.3 366.4z" fill="#93b8e0" stroke="#93b8e0"/><path d="M123.3 389.1L475.5 504.9M475.5 482.2L123.3 366.4" fill="none" stroke="#6b7278"/><path d="M500.8 504.7L505.5 502.5L505.5 479.7L500.8 481.9z" fill="#728fae" stroke="#728fae"/><path d="M500.8 504.7L505.5 502.5M505.5 479.7L500.8 481.9" fill="none" stroke="#6b7278"/><path d="M494.9 506.2L500.8 504.7L500.8 481.9L494.9 483.4z" fill="#7a99bb" stroke="#7a99bb"/><path d="M494.9 506.2L500.8 504.7M500.8 481.9L494.9 483.4" fill="none" stroke="#6b7278"/><path d="M475.5 504.9L481.6 506.3L481.6 483.5L475.5 482.2z" fill="#91b5dd" stroke="#91b5dd"/><path d="M475.5 504.9L481.6 506.3M481.6 483.5L475.5 482.2" fill="none" stroke="#6b7278"/><path d="M488.2 506.8L494.9 506.2L494.9 483.4L488.2 484z" fill="#83a3c7" stroke="#83a3c7"/><path d="M488.2 506.8L494.9 506.2M494.9 483.4L488.2 484" fill="none" stroke="#6b7278"/><path d="M481.6 506.3L488.2 506.8L488.2 484L481.6 483.5z" fill="#8aadd3" stroke="#8aadd3"/><path d="M481.6 506.3L488.2 506.8M488.2 484L481.6 483.5" fill="none" stroke="#6b7278"/><path d="M475.5 482.2L481.6 483.5L488.2 484L494.9 483.4L500.8 481.9L505.5 479.7L764.4 306L767.4 303.2L768.3 300.1L767.2 297L764 294.2L759.2 292L406.9 176.2L400.9 174.8L394.2 174.4L387.6 174.9L381.7 176.4L377 178.7L118 352.3L115.1 355.1L114.1 358.3L115.3 361.4L118.5 364.2L123.3 366.4z" fill="#9cc3ed" stroke="#6b7278"/><clipPath id="c1"><path d="M204 353.5L205.4 352.2L206 350.8L205.9 349.4L205 348L203.4 346.8L201.1 345.9L198.4 345.2L195.5 344.9L192.4 345L189.6 345.4L187 346.2L185 347.2L183.6 348.5L182.9 349.9L183 351.3L183.9 352.6L185.6 353.8L187.8 354.8L190.5 355.4L193.5 355.8L196.5 355.7L199.4 355.3L201.9 354.5z"/></clipPath><g clip-path="url(#c1)"><path d="M204 353.5L205.4 352.2L206 350.8L205.9 349.4L205 348L203.4 346.8L201.1 345.9L198.4 345.2L195.5 344.9L192.4 345L189.6 345.4L187 346.2L185 347.2L183.6 348.5L182.9 349.9L183 351.3L183.9 352.6L185.6 353.8L187.8 354.8L190.5 355.4L193.5 355.8L196.5 355.7L199.4 355.3L201.9 354.5z" fill="#4e5459"/><path d="M195.5 344.9L192.4 345L192.4 367.7L195.5 367.7z" fill="#5a6168" stroke="#5a6168"/><path d="M198.4 345.2L195.5 344.9L195.5 367.7L198.4 368z" fill="#5e666d" stroke="#5e666d"/><path d="M192.4 345L189.6 345.4L189.6 368.2L192.4 367.7z" fill="#565c63" stroke="#565c63"/><path d="M201.1 345.9L198.4 345.2L198.4 368L201.1 368.6z" fill="#626970" stroke="#626970"/><path d="M189.6 345.4L187 346.2L187 368.9L189.6 368.2z" fill="#51575d" stroke="#51575d"/><path d="M203.4 346.8L201.1 345.9L201.1 368.6L203.4 369.6z" fill="#646c73" stroke="#646c73"/><path d="M187 346.2L185 347.2L185 370L187 368.9z" fill="#4c5358" stroke="#4c5358"/><path d="M205 348L203.4 346.8L203.4 369.6L205 370.8z" fill="#666e75" stroke="#666e75"/><path d="M185 347.2L183.6 348.5L183.6 371.2L185 370z" fill="#494f54" stroke="#494f54"/><path d="M205.9 349.4L205 348L205 370.8L205.9 372.2z" fill="#666e75" stroke="#666e75"/><path d="M183.6 348.5L182.9 349.9L182.9 372.6L183.6 371.2z" fill="#494f54" stroke="#494f54"/><path d="M206 350.8L205.9 349.4L205.9 372.2L206 373.6z" fill="#656d74" stroke="#656d74"/></g><path d="M204 353.5L205.4 352.2L206 350.8L205.9 349.4L205 348L203.4 346.8L201.1 345.9L198.4 345.2L195.5 344.9L192.4 345L189.6 345.4L187 346.2L185 347.2L183.6 348.5L182.9 349.9L183 351.3L183.9 352.6L185.6 353.8L187.8 354.8L190.5 355.4L193.5 355.8L196.5 355.7L199.4 355.3L201.9 354.5z" fill="none" stroke="#6b7278"/><clipPath id="c2"><path d="M492.8 448.4L494.2 447.1L494.9 445.7L494.7 444.3L493.8 443L492.2 441.8L490 440.8L487.3 440.2L484.3 439.8L481.3 439.9L478.4 440.3L475.8 441.1L473.8 442.1L472.4 443.4L471.7 444.8L471.9 446.2L472.8 447.6L474.4 448.8L476.6 449.7L479.3 450.4L482.3 450.7L485.3 450.6L488.2 450.2L490.8 449.4z"/></clipPath><g clip-path="url(#c2)"><path d="M492.8 448.4L494.2 447.1L494.9 445.7L494.7 444.3L493.8 443L492.2 441.8L490 440.8L487.3 440.2L484.3 439.8L481.3 439.9L478.4 440.3L475.8 441.1L473.8 442.1L472.4 443.4L471.7 444.8L471.9 446.2L472.8 447.6L474.4 448.8L476.6 449.7L479.3 450.4L482.3 450.7L485.3 450.6L488.2 450.2L490.8 449.4z" fill="#4e5459"/><path d="M484.3 439.8L481.3 439.9L481.3 462.7L484.3 462.6z" fill="#5a6168" stroke="#5a6168"/><path d="M487.3 440.2L484.3 439.8L484.3 462.6L487.3 462.9z" fill="#5e666d" stroke="#5e666d"/><path d="M481.3 439.9L478.4 440.3L478.4 463.1L481.3 462.7z" fill="#565c63" stroke="#565c63"/><path d="M490 440.8L487.3 440.2L487.3 462.9L490 463.6z" fill="#626970" stroke="#626970"/><path d="M478.4 440.3L475.8 441.1L475.8 463.9L478.4 463.1z" fill="#51575d" stroke="#51575d"/><path d="M492.2 441.8L490 440.8L490 463.6L492.2 464.5z" fill="#646c73" stroke="#646c73"/><path d="M475.8 441.1L473.8 442.1L473.8 464.9L475.8 463.9z" fill="#4c5358" stroke="#4c5358"/><path d="M493.8 443L492.2 441.8L492.2 464.5L493.8 465.7z" fill="#666e75" stroke="#666e75"/><path d="M473.8 442.1L472.4 443.4L472.4 466.2L473.8 464.9z" fill="#494f54" stroke="#494f54"/><path d="M494.7 444.3L493.8 443L493.8 465.7L494.7 467.1z" fill="#666e75" stroke="#666e75"/><path d="M472.4 443.4L471.7 444.8L471.7 467.6L472.4 466.2z" fill="#494f54" stroke="#494f54"/><path d="M494.9 445.7L494.7 444.3L494.7 467.1L494.9 468.5z" fill="#656d74" stroke="#656d74"/></g><path d="M492.8 448.4L494.2 447.1L494.9 445.7L494.7 444.3L493.8 443L492.2 441.8L490 440.8L487.3 440.2L484.3 439.8L481.3 439.9L478.4 440.3L475.8 441.1L473.8 442.1L472.4 443.4L471.7 444.8L471.9 446.2L472.8 447.6L474.4 448.8L476.6 449.7L479.3 450.4L482.3 450.7L485.3 450.6L488.2 450.2L490.8 449.4z" fill="none" stroke="#6b7278"/><clipPath id="c3"><path d="M408.7 216.2L410.1 214.9L410.7 213.5L410.6 212.1L409.7 210.8L408.1 209.6L405.8 208.6L403.1 208L400.2 207.6L397.2 207.7L394.3 208.1L391.7 208.9L389.7 209.9L388.3 211.2L387.6 212.6L387.7 214L388.6 215.4L390.3 216.6L392.5 217.5L395.2 218.2L398.2 218.5L401.2 218.4L404.1 218L406.6 217.2z"/></clipPath><g clip-path="url(#c3)"><path d="M408.7 216.2L410.1 214.9L410.7 213.5L410.6 212.1L409.7 210.8L408.1 209.6L405.8 208.6L403.1 208L400.2 207.6L397.2 207.7L394.3 208.1L391.7 208.9L389.7 209.9L388.3 211.2L387.6 212.6L387.7 214L388.6 215.4L390.3 216.6L392.5 217.5L395.2 218.2L398.2 218.5L401.2 218.4L404.1 218L406.6 217.2z" fill="#4e5459"/><path d="M400.2 207.6L397.2 207.7L397.2 230.5L400.2 230.4z" fill="#5a6168" stroke="#5a6168"/><path d="M403.1 208L400.2 207.6L400.2 230.4L403.1 230.7z" fill="#5e666d" stroke="#5e666d"/><path d="M397.2 207.7L394.3 208.1L394.3 230.9L397.2 230.5z" fill="#565c63" stroke="#565c63"/><path d="M405.8 208.6L403.1 208L403.1 230.7L405.8 231.4z" fill="#626970" stroke="#626970"/><path d="M394.3 208.1L391.7 208.9L391.7 231.7L394.3 230.9z" fill="#51575d" stroke="#51575d"/><path d="M408.1 209.6L405.8 208.6L405.8 231.4L408.1 232.3z" fill="#646c73" stroke="#646c73"/><path d="M391.7 208.9L389.7 209.9L389.7 232.7L391.7 231.7z" fill="#4c5358" stroke="#4c5358"/><path d="M409.7 210.8L408.1 209.6L408.1 232.3L409.7 233.5z" fill="#666e75" stroke="#666e75"/><path d="M389.7 209.9L388.3 211.2L388.3 234L389.7 232.7z" fill="#494f54" stroke="#494f54"/><path d="M410.6 212.1L409.7 210.8L409.7 233.5L410.6 234.9z" fill="#666e75" stroke="#666e75"/><path d="M388.3 211.2L387.6 212.6L387.6 235.4L388.3 234z" fill="#494f54" stroke="#494f54"/><path d="M410.7 213.5L410.6 212.1L410.6 234.9L410.7 236.3z" fill="#656d74" stroke="#656d74"/></g><path d="M408.7 216.2L410.1 214.9L410.7 213.5L410.6 212.1L409.7 210.8L408.1 209.6L405.8 208.6L403.1 208L400.2 207.6L397.2 207.7L394.3 208.1L391.7 208.9L389.7 209.9L388.3 211.2L387.6 212.6L387.7 214L388.6 215.4L390.3 216.6L392.5 217.5L395.2 218.2L398.2 218.5L401.2 218.4L404.1 218L406.6 217.2z" fill="none" stroke="#6b7278"/><clipPath id="c4"><path d="M697.5 311.1L698.9 309.9L699.6 308.5L699.4 307.1L698.5 305.7L696.9 304.5L694.7 303.6L692 302.9L689 302.6L686 302.7L683.1 303.1L680.5 303.8L678.5 304.9L677.1 306.2L676.4 307.5L676.6 309L677.5 310.3L679.1 311.5L681.3 312.5L684 313.1L687 313.5L690 313.4L692.9 313L695.5 312.2z"/></clipPath><g clip-path="url(#c4)"><path d="M697.5 311.1L698.9 309.9L699.6 308.5L699.4 307.1L698.5 305.7L696.9 304.5L694.7 303.6L692 302.9L689 302.6L686 302.7L683.1 303.1L680.5 303.8L678.5 304.9L677.1 306.2L676.4 307.5L676.6 309L677.5 310.3L679.1 311.5L681.3 312.5L684 313.1L687 313.5L690 313.4L692.9 313L695.5 312.2z" fill="#4e5459"/><path d="M689 302.6L686 302.7L686 325.4L689 325.4z" fill="#5a6168" stroke="#5a6168"/><path d="M692 302.9L689 302.6L689 325.4L692 325.7z" fill="#5e666d" stroke="#5e666d"/><path d="M686 302.7L683.1 303.1L683.1 325.9L686 325.4z" fill="#565c63" stroke="#565c63"/><path d="M694.7 303.6L692 302.9L692 325.7L694.7 326.3z" fill="#626970" stroke="#626970"/><path d="M683.1 303.1L680.5 303.8L680.5 326.6L683.1 325.9z" fill="#51575d" stroke="#51575d"/><path d="M696.9 304.5L694.7 303.6L694.7 326.3L696.9 327.3z" fill="#646c73" stroke="#646c73"/><path d="M680.5 303.8L678.5 304.9L678.5 327.7L680.5 326.6z" fill="#4c5358" stroke="#4c5358"/><path d="M698.5 305.7L696.9 304.5L696.9 327.3L698.5 328.5z" fill="#666e75" stroke="#666e75"/><path d="M678.5 304.9L677.1 306.2L677.1 328.9L678.5 327.7z" fill="#494f54" stroke="#494f54"/><path d="M699.4 307.1L698.5 305.7L698.5 328.5L699.4 329.9z" fill="#666e75" stroke="#666e75"/><path d="M677.1 306.2L676.4 307.5L676.4 330.3L677.1 328.9z" fill="#494f54" stroke="#494f54"/><path d="M699.6 308.5L699.4 307.1L699.4 329.9L699.6 331.3z" fill="#656d74" stroke="#656d74"/></g><path d="M697.5 311.1L698.9 309.9L699.6 308.5L699.4 307.1L698.5 305.7L696.9 304.5L694.7 303.6L692 302.9L689 302.6L686 302.7L683.1 303.1L680.5 303.8L678.5 304.9L677.1 306.2L676.4 307.5L676.6 309L677.5 310.3L679.1 311.5L681.3 312.5L684 313.1L687 313.5L690 313.4L692.9 313L695.5 312.2z" fill="none" stroke="#6b7278"/><clipPath id="c5"><path d="M468.5 381.3L470.7 379.4L472 377.4L472.4 375.3L471.9 373.2L470.4 371.2L468.1 369.4L465 367.9L461.3 366.7L457.2 365.8L452.8 365.4L448.3 365.5L443.9 365.9L439.8 366.8L436.2 368.1L433.3 369.7L431.1 371.5L429.8 373.6L429.4 375.7L430 377.8L431.4 379.7L433.7 381.6L436.8 383.1L440.5 384.3L444.6 385.1L449 385.5L453.5 385.5L457.9 385L462 384.1L465.6 382.9z"/></clipPath><g clip-path="url(#c5)"><path d="M468.5 381.3L470.7 379.4L472 377.4L472.4 375.3L471.9 373.2L470.4 371.2L468.1 369.4L465 367.9L461.3 366.7L457.2 365.8L452.8 365.4L448.3 365.5L443.9 365.9L439.8 366.8L436.2 368.1L433.3 369.7L431.1 371.5L429.8 373.6L429.4 375.7L430 377.8L431.4 379.7L433.7 381.6L436.8 383.1L440.5 384.3L444.6 385.1L449 385.5L453.5 385.5L457.9 385L462 384.1L465.6 382.9z" fill="#4e5459"/><path d="M452.8 365.4L448.3 365.5L448.3 388.2L452.8 388.2z" fill="#5b6268" stroke="#5b6268"/><path d="M457.2 365.8L452.8 365.4L452.8 388.2L457.2 388.6z" fill="#5e656c" stroke="#5e656c"/><path d="M448.3 365.5L443.9 365.9L443.9 388.7L448.3 388.2z" fill="#575e64" stroke="#575e64"/><path d="M461.3 366.7L457.2 365.8L457.2 388.6L461.3 389.4z" fill="#61686f" stroke="#61686f"/><path d="M443.9 365.9L439.8 366.8L439.8 389.6L443.9 388.7z" fill="#535a60" stroke="#535a60"/><path d="M465 367.9L461.3 366.7L461.3 389.4L465 390.6z" fill="#636b72" stroke="#636b72"/><path d="M439.8 366.8L436.2 368.1L436.2 390.9L439.8 389.6z" fill="#50565c" stroke="#50565c"/><path d="M468.1 369.4L465 367.9L465 390.6L468.1 392.2z" fill="#656d74" stroke="#656d74"/><path d="M436.2 368.1L433.3 369.7L433.3 392.5L436.2 390.9z" fill="#4c5258" stroke="#4c5258"/><path d="M470.4 371.2L468.1 369.4L468.1 392.2L470.4 394z" fill="#666e75" stroke="#666e75"/><path d="M433.3 369.7L431.1 371.5L431.1 394.3L433.3 392.5z" fill="#494f54" stroke="#494f54"/><path d="M471.9 373.2L470.4 371.2L470.4 394L471.9 396z" fill="#666e75" stroke="#666e75"/><path d="M431.1 371.5L429.8 373.6L429.8 396.3L431.1 394.3z" fill="#494f54" stroke="#494f54"/><path d="M472.4 375.3L471.9 373.2L471.9 396L472.4 398.1z" fill="#656d75" stroke="#656d75"/><path d="M429.8 373.6L429.4 375.7L429.4 398.4L429.8 396.3z" fill="#494f54" stroke="#494f54"/></g><path d="M468.5 381.3L470.7 379.4L472 377.4L472.4 375.3L471.9 373.2L470.4 371.2L468.1 369.4L465 367.9L461.3 366.7L457.2 365.8L452.8 365.4L448.3 365.5L443.9 365.9L439.8 366.8L436.2 368.1L433.3 369.7L431.1 371.5L429.8 373.6L429.4 375.7L430 377.8L431.4 379.7L433.7 381.6L436.8 383.1L440.5 384.3L444.6 385.1L449 385.5L453.5 385.5L457.9 385L462 384.1L465.6 382.9z" fill="none" stroke="#6b7278"/><path d="M352.9 376.1L350 375.4L346.7 375.3L343.5 375.7L340.8 376.6L338.9 377.8L338.1 379.3L338.4 380.8L339.8 382.2L342.1 383.3L363.2 390.3L366.2 390.9L369.5 391.1L372.6 390.7L375.3 389.8L377.2 388.5L378.1 387L377.8 385.5L376.4 384.1L374.1 383z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 3" fill-opacity="0.75"/><path d="M429.4 324.8L426.4 324.1L423.1 324L420 324.4L417.3 325.3L415.4 326.6L414.5 328L414.8 329.6L416.2 331L418.5 332.1L439.7 339L442.7 339.7L445.9 339.8L449.1 339.4L451.8 338.5L453.7 337.3L454.5 335.8L454.2 334.2L452.9 332.8L450.5 331.7z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 3" fill-opacity="0.75"/><path d="M462.1 411.9L459.2 411.3L455.9 411.2L452.7 411.6L450 412.4L448.1 413.7L447.3 415.2L447.6 416.7L449 418.1L451.3 419.2L472.4 426.2L475.4 426.8L478.7 427L481.8 426.6L484.5 425.7L486.4 424.4L487.3 422.9L487 421.4L485.6 420L483.3 418.9z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 3" fill-opacity="0.75"/><path d="M538.6 360.7L535.6 360L532.3 359.9L529.2 360.3L526.5 361.2L524.6 362.4L523.7 363.9L524 365.5L525.4 366.9L527.7 368L548.9 374.9L551.9 375.6L555.1 375.7L558.3 375.3L561 374.4L562.9 373.1L563.7 371.7L563.4 370.1L562 368.7L559.7 367.6z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="5 3" fill-opacity="0.75"/><path d="M358.1 383.2L467.3 419.1L543.7 367.8L434.5 331.9z" fill="none" stroke="#1f6fd0" stroke-width="1" stroke-dasharray="2 4"/><path d="M105.7 360.6L352.3 441.6" fill="none" stroke="#1f6fd0" stroke-width="1.2"/><path d="M352.3 441.6L450.9 375.5" fill="none" stroke="#1f6fd0" stroke-width="1.2"/><rect x="208.9" y="383.1" width="40.1" height="21" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="229" y="397.1" font-size="13" fill="#222" text-anchor="middle">X 70</text><rect x="331.8" y="405.8" width="40.1" height="21" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="351.8" y="419.8" font-size="13" fill="#222" text-anchor="middle">Y 40</text><circle cx="105.7" cy="360.6" r="5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><path d="M557.7 372.8L587.2 382.9" fill="none" stroke="#1f6fd0" stroke-width="2.5"/><path d="M595.7 385.8L585.6 387.6L588.8 378.2z" fill="#1f6fd0"/><path d="M529.7 362.8L500.2 352.7" fill="none" stroke="#1f6fd0" stroke-width="2.5"/><path d="M491.7 349.8L501.8 348L498.6 357.4z" fill="#1f6fd0"/><rect x="577.2" y="389.8" width="61.1" height="21" rx="3" fill="#fff"/><text x="607.7" y="403.8" font-size="13" fill="#222" text-anchor="middle">±1.5 mm</text></svg>
\ No newline at end of file
```
