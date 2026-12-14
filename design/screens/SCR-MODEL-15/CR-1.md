---
id: SCR-MODEL-15.CR-1
target: SCR-MODEL-15
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: cc96fecc0338
to: e7fb541dddfa
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/diffuser.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 300 120" width="300" height="120" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="300" height="120" fill="#f7f8fa"/><path d="M14 8L286 8L286 112L14 112z" fill="#d4d9de" stroke="#6b7278"/><ellipse cx="150" cy="60" rx="84" ry="40" fill="#59616a" stroke="#1f6fd0" stroke-width="2"/><ellipse cx="150" cy="60" rx="80" ry="36" fill="#f5ecc4" stroke="#1f6fd0" stroke-width="1.6" stroke-dasharray="6 3"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/hinge.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 300 120" width="300" height="120" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="300" height="120" fill="#f7f8fa"/><path d="M24 40L138 40L138 76L24 76z" fill="#9cc3ee" stroke="#6b7278"/><path d="M162 40L276 40L276 76L162 76z" fill="#9cc3ee" stroke="#6b7278"/><path d="M130 70L170 70L170 76L130 76z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6"/><text x="81" y="62" font-size="13" fill="#222" text-anchor="middle">Body 1</text><text x="219" y="62" font-size="13" fill="#222" text-anchor="middle">Body 2</text><rect x="122.9" y="88" width="54.1" height="21" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="150" y="102" font-size="13" fill="#222" text-anchor="middle">0.4 mm</text><path d="M150 78L150 88" fill="none" stroke="#1f6fd0"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,87 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/model"
+@Screen(title: "Print features", id: "SCR-MODEL-15", device: .fit, chrome: "none")
+
+WindowWithStates(title: "flying-toaster — HackCAD") window: {
+  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "2 bodies selected", hint: "Body shown with the spring behind the front wall") tools: {
+    PrintTools(active: "Print features ▾")
+  } left: {
+    LeftPanel(shelves: ["Hardware", "Printer parts", "Motion", "Electronics"]) {
+      TreeWidgetItem("Outer") { ProcessChip(process: "print") }
+      TreeWidgetItem("Liner") { ProcessChip(process: "print", on: true) }.selected()
+      TreeWidgetItem("Lever") { ProcessChip(process: "print", on: true) }.selected()
+    }
+  } viewport: {
+    Viewport(picture: "SCR-MODEL-15/viewport.svg", cube: "shared/cube-iso.svg")
+  } right: {
+    Label("Spring").bold().padding(.horizontal, 6)
+    VBoxLayout(spacing: 11) {
+      HStack(spacing: 6) {
+        FormLayout {
+          FormRow("Moving body:") { LineEdit("Lever", clearButtonEnabled: true) }
+          FormRow("Fixed body:") { LineEdit("Liner", clearButtonEnabled: true) }
+          FormRow("Type:") { ComboBox(items: ["Zigzag flexure"], currentText: "Zigzag flexure") }
+          FormRow("Turns:") { SpinBox(value: 4) }
+          FormRow("Travel:") { LineEdit("=lever_travel") }
+        }
+        .id("E3")
+        Callout(3)
+      }
+      FormLayout {
+        FormRow("Clearance:") { LineEdit("0.4 mm").state(.focused).frame(width: 64); PushButton("Test fit").id("E6"); Callout(6) }
+      }
+      HStack(spacing: 6) { Text("0.4 mm: print-in-place gap for this printer").font(.caption).foregroundStyle(.secondary).id("E5"); Callout(5) }
+      Divider()
+      Text("Travel 30 mm · Clearance 0.4 mm").foregroundStyle(.secondary)
+      Spacer()
+      OkCancel()
+    }
+    .padding(6).frame(maxHeight: .infinity)
+  } history: {
+    Step(label: "Shell 1"); Step(label: "Lever slot"); Step(label: "Lever"); Step(label: "Spring 1 · preview", state: "active")
+    RollbackBar()
+  }
+} states: {
+  StatePanel(caption: "Snap fit", width: 450) {
+    Image("SCR-MODEL-15/snap.svg").resizable().frame(width: 300, height: 120)
+    HStack(spacing: 6) {
+      FormLayout {
+        FormRow("Body with hook:") { LineEdit("Front shell") }
+        FormRow("Body with catch:") { LineEdit("Back shell") }
+        FormRow("Number:") { SpinBox(value: 2) }
+        FormRow("Width:") { LineEdit("8 mm") }
+        FormRow("Overlap:") { LineEdit("0.6 mm") }
+        FormRow("Clearance:") { LineEdit("0.2 mm"); PushButton("Test fit") }
+      }
+      .id("E1")
+      Callout(1)
+    }
+  }
+  StatePanel(caption: "Living hinge", width: 450) {
+    Image("SCR-MODEL-15/hinge.svg").resizable().frame(width: 300, height: 120)
+    HStack(spacing: 6) {
+      FormLayout {
+        FormRow("Body 1:") { LineEdit("Box") }
+        FormRow("Body 2:") { LineEdit("Lid") }
+        FormRow("Thickness:") { LineEdit("0.4 mm") }
+        FormRow("Gap:") { LineEdit("2 mm") }
+      }
+      .id("E2")
+      Callout(2)
+    }
+  }
+  StatePanel(caption: "Diffuser", width: 450) {
+    Image("SCR-MODEL-15/diffuser.svg").resizable().frame(width: 300, height: 120)
+    HStack(spacing: 6) {
+      FormLayout {
+        FormRow("Opening edge:") { LineEdit("Oval opening", clearButtonEnabled: true) }
+        FormRow("Thickness:") { LineEdit("=window_t") }
+        FormRow("Inset:") { LineEdit("0.2 mm") }
+        FormRow("Material:") { ComboBox(items: ["PETG translucent"], currentText: "PETG translucent") }
+      }
+      .id("E4")
+      Callout(4)
+    }
+  }
+}
--- /dev/null
+++ b/snap.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 300 120" width="300" height="120" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="300" height="120" fill="#f7f8fa"/><path d="M20 70L280 70L280 108L20 108z" fill="#d4d9de" stroke="#6b7278"/><path d="M66 70L104 70L104 82L96 82L96 108L66 108z" fill="#59616a" stroke="#6b7278"/><path d="M70 20L92 20L92 72L101 76L92 96L70 96z" fill="#9cc3ee" stroke="#6b7278"/><path d="M196 70L234 70L234 82L226 82L226 108L196 108z" fill="#59616a" stroke="#6b7278"/><path d="M200 20L222 20L222 72L231 76L222 96L200 96z" fill="#9cc3ee" stroke="#6b7278"/><path d="M20 12L280 12L280 32L20 32z" fill="#9cc3ee" stroke="#6b7278"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M252.4 74.6L246 74.8L248 74.9L251.4 74.8z" fill="#c9ced3" stroke="#c9ced3"/><path d="M258.7 75.3L252.4 74.6L251.4 74.8L254.7 75.2z" fill="#c5cacf" stroke="#c5cacf"/><path d="M246 74.8L239.8 75.7L244.8 75.4L248 74.9z" fill="#cdd2d7" stroke="#cdd2d7"/><path d="M264.4 76.7L258.7 75.3L254.7 75.2L257.7 75.9z" fill="#c2c7cb" stroke="#c2c7cb"/><path d="M239.8 75.7L234.4 77.3L241.9 76.2L244.8 75.4z" fill="#d2d7dc" stroke="#d2d7dc"/><path d="M234.4 77.3L230 79.5L239.6 77.4L241.9 76.2z" fill="#d4d9de" stroke="#d4d9de"/><path d="M251.4 74.8L248 74.9L250.3 79.1L250.3 79.1z" fill="#d1d6db" stroke="#d1d6db"/><path d="M254.7 75.2L251.4 74.8L250.3 79.1L250.3 79.1z" fill="#d0d5da" stroke="#d0d5da"/><path d="M248 74.9L244.8 75.4L250.2 79.1L250.3 79.1z" fill="#d2d7dc" stroke="#d2d7dc"/><path d="M257.7 75.9L254.7 75.2L250.3 79.1L250.4 79.1z" fill="#cfd4d8" stroke="#cfd4d8"/><path d="M244.8 75.4L241.9 76.2L250.2 79.1L250.2 79.1z" fill="#d4d9de" stroke="#d4d9de"/><path d="M241.9 76.2L239.6 77.4L250.1 79.1L250.2 79.1z" fill="#d4d9de" stroke="#d4d9de"/><path d="M104 419.3L104.5 424.4L104.5 189.6L104 184.4z" fill="#cbd0d5" stroke="#cbd0d5"/><path d="M230 79.5L125.6 149.5L135.2 147.4L239.6 77.4z" fill="#d5dadf" stroke="#d5dadf"/><path d="M104.5 424.4L107.8 429.4L107.8 194.5L104.5 189.6z" fill="#cdd2d7" stroke="#cdd2d7"/><path d="M239.6 77.4L135.2 147.4L146 149L250.1 79.1z" fill="#d4d9de" stroke="#d4d9de"/><path d="M107.8 429.4L113.7 433.7L113.7 198.8L107.8 194.5z" fill="#cdd2d7" stroke="#cdd2d7"/><path d="M113.7 433.7L121.8 437.2L121.8 202.3L113.7 198.8z" fill="#cacfd4" stroke="#cacfd4"/><path d="M568.3 176.6L264.4 76.7L257.7 75.9L561.6 175.8z" fill="#c1c6ca" stroke="#c1c6ca"/><path d="M561.6 175.8L257.7 75.9L250.4 79.1L554 178.9z" fill="#ced3d8" stroke="#ced3d8"/><path d="M593.6 457.7L596 452.7L596 217.8L593.6 222.8z" fill="#94979b" stroke="#94979b"/><path d="M108.3 168.3L106.1 173.1L112 163L113.9 158.9z" fill="#d5d9de" stroke="#d5d9de"/><path d="M118 155.2L113.9 158.9L122.7 152.2L125.6 149.5z" fill="#d5dadf" stroke="#d5dadf"/><path d="M104 184.4L104.5 189.6L106.5 178L106.1 173.1z" fill="#d1d6db" stroke="#d1d6db"/><path d="M113.9 158.9L112 163L121.3 155.1L122.7 152.2z" fill="#d6dadf" stroke="#d6dadf"/><path d="M125.6 149.5L122.7 152.2L133.7 148.8L135.2 147.4z" fill="#d5dadf" stroke="#d5dadf"/><path d="M106.1 173.1L106.5 178L112.4 167.1L112 163z" fill="#d5dadf" stroke="#d5dadf"/><path d="M588.5 462.3L593.6 457.7L593.6 222.8L588.5 227.4z" fill="#94979b" stroke="#94979b"/><path d="M122.7 152.2L121.3 155.1L132.9 150.3L133.7 148.8z" fill="#d6dadf" stroke="#d6dadf"/><path d="M104.5 189.6L107.8 194.5L109.7 182.6L106.5 178z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M112 163L112.4 167.1L121.6 158.2L121.3 155.1z" fill="#d6dbe0" stroke="#d6dbe0"/><path d="M135.2 147.4L133.7 148.8L145.9 149L146 149z" fill="#d5d9de" stroke="#d5d9de"/><path d="M133.7 148.8L132.9 150.3L145.9 149L145.9 149z" fill="#d5dadf" stroke="#d5dadf"/><path d="M121.3 155.1L121.6 158.2L133.1 151.9L132.9 150.3z" fill="#d6dbe0" stroke="#d6dbe0"/><path d="M106.5 178L109.7 182.6L115.1 171.1L112.4 167.1z" fill="#d6dbdf" stroke="#d6dbdf"/><path d="M132.9 150.3L133.1 151.9L145.9 149.1L145.9 149z" fill="#d5dadf" stroke="#d5dadf"/><path d="M133.1 151.9L134.1 153.5L145.9 149.1L145.9 149.1z" fill="#d5dadf" stroke="#d5dadf"/><path d="M112.4 167.1L115.1 171.1L123.5 161.1L121.6 158.2z" fill="#d7dbe0" stroke="#d7dbe0"/><path d="M121.6 158.2L123.5 161.1L134.1 153.5L133.1 151.9z" fill="#d6dbe0" stroke="#d6dbe0"/><path d="M134.1 153.5L135.9 154.8L146 149.1L145.9 149.1z" fill="#d5dadf" stroke="#d5dadf"/><path d="M107.8 194.5L113.7 198.8L115.3 186.8L109.7 182.6z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M135.9 154.8L138.4 155.9L146 149.1L146 149.1z" fill="#d5dadf" stroke="#d5dadf"/><path d="M123.5 161.1L127 163.6L135.9 154.8L134.1 153.5z" fill="#d6dbe0" stroke="#d6dbe0"/><path d="M109.7 182.6L115.3 186.8L119.8 174.6L115.1 171.1z" fill="#d6dadf" stroke="#d6dadf"/><path d="M115.1 171.1L119.8 174.6L127 163.6L123.5 161.1z" fill="#d6dbe0" stroke="#d6dbe0"/><path d="M113.7 198.8L121.8 202.3L123 190.1L115.3 186.8z" fill="#d0d5da" stroke="#d0d5da"/><path d="M127 163.6L131.7 165.7L138.4 155.9L135.9 154.8z" fill="#d6dbe0" stroke="#d6dbe0"/><path d="M115.3 186.8L123 190.1L126.4 177.4L119.8 174.6z" fill="#d5dadf" stroke="#d5dadf"/><path d="M119.8 174.6L126.4 177.4L131.7 165.7L127 163.6z" fill="#d6dbe0" stroke="#d6dbe0"/><path d="M596 217.8L595.5 212.6L593.5 201.4L593.9 206.2z" fill="#94979b" stroke="#94979b"/><path d="M573 178.6L568.3 176.6L561.6 175.8L564.1 176.9z" fill="#c0c4c9" stroke="#c0c4c9"/><path d="M121.8 437.2L425.6 537.1L425.6 302.2L121.8 202.3z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M587.6 191.5L584.9 187.5L576.5 181.2L578.4 184.1z" fill="#aeb2b6" stroke="#aeb2b6"/><path d="M593.9 206.2L593.5 201.4L587.6 191.5L588 195.7z" fill="#9ea2a6" stroke="#9ea2a6"/><path d="M576.5 181.2L573 178.6L564.1 176.9L565.9 178.2z" fill="#bfc3c8" stroke="#bfc3c8"/><path d="M593.6 222.8L596 217.8L593.9 206.2L591.7 211z" fill="#94979b" stroke="#94979b"/><path d="M578.4 184.1L576.5 181.2L565.9 178.2L566.9 179.7z" fill="#bec3c7" stroke="#bec3c7"/><path d="M588 195.7L587.6 191.5L578.4 184.1L578.7 187.1z" fill="#afb3b7" stroke="#afb3b7"/><path d="M564.1 176.9L561.6 175.8L554 178.9L554 178.9z" fill="#ced3d8" stroke="#ced3d8"/><path d="M591.7 211L593.9 206.2L588 195.7L586.1 199.7z" fill="#a2a6aa" stroke="#a2a6aa"/><path d="M565.9 178.2L564.1 176.9L554 178.9L554.1 179z" fill="#cdd2d7" stroke="#cdd2d7"/><path d="M578.7 187.1L578.4 184.1L566.9 179.7L567.1 181.3z" fill="#bfc4c8" stroke="#bfc4c8"/><path d="M566.9 179.7L565.9 178.2L554.1 179L554.1 179z" fill="#cdd2d7" stroke="#cdd2d7"/><path d="M567.1 181.3L566.9 179.7L554.1 179L554.1 179z" fill="#ced3d7" stroke="#ced3d7"/><path d="M586.1 199.7L588 195.7L578.7 187.1L577.3 190z" fill="#b2b6bb" stroke="#b2b6bb"/><path d="M588.5 227.4L593.6 222.8L591.7 211L586.8 215.4z" fill="#999da1" stroke="#999da1"/><path d="M566.3 182.9L567.1 181.3L554.1 179L554.1 179z" fill="#ced3d8" stroke="#ced3d8"/><path d="M577.3 190L578.7 187.1L567.1 181.3L566.3 182.9z" fill="#c1c6cb" stroke="#c1c6cb"/><path d="M564.8 184.3L566.3 182.9L554.1 179L554 179z" fill="#cfd4d9" stroke="#cfd4d9"/><path d="M586.8 215.4L591.7 211L586.1 199.7L582 203.4z" fill="#a8acb0" stroke="#a8acb0"/><path d="M484.2 532.2L588.5 462.3L588.5 227.4L484.2 297.4z" fill="#969a9d" stroke="#969a9d"/><path d="M574.4 192.7L577.3 190L566.3 182.9L564.8 184.3z" fill="#c4c9ce" stroke="#c4c9ce"/><path d="M582 203.4L586.1 199.7L577.3 190L574.4 192.7z" fill="#b7bbbf" stroke="#b7bbbf"/><path d="M138.4 155.9L442.3 255.8L449.6 248.9L146 149.1z" fill="#d5dadf" stroke="#d5dadf"/><path d="M131.7 165.7L435.6 265.5L442.3 255.8L138.4 155.9z" fill="#d6dbdf" stroke="#d6dbdf"/><path d="M121.8 202.3L425.6 302.2L426.8 289.9L123 190.1z" fill="#ced3d8" stroke="#ced3d8"/><path d="M126.4 177.4L430.2 277.3L435.6 265.5L131.7 165.7z" fill="#d6dbdf" stroke="#d6dbdf"/><path d="M123 190.1L426.8 289.9L430.2 277.3L126.4 177.4z" fill="#d5dadf" stroke="#d5dadf"/><path d="M460.4 254.3L564.8 184.3L554 179L449.9 248.9z" fill="#d0d5da" stroke="#d0d5da"/><path d="M484.2 297.4L588.5 227.4L586.8 215.4L482.5 285.3z" fill="#9da1a5" stroke="#9da1a5"/><path d="M470 262.7L574.4 192.7L564.8 184.3L460.4 254.3z" fill="#c6cbd0" stroke="#c6cbd0"/><path d="M482.5 285.3L586.8 215.4L582 203.4L477.6 273.4z" fill="#abafb4" stroke="#abafb4"/><path d="M476.8 536L484.2 532.2L484.2 297.4L476.8 301.2z" fill="#9a9ea2" stroke="#9a9ea2"/><path d="M477.6 273.4L582 203.4L574.4 192.7L470 262.7z" fill="#babec2" stroke="#babec2"/><path d="M467.5 538.8L476.8 536L476.8 301.2L467.5 303.9z" fill="#a3a7ab" stroke="#a3a7ab"/><path d="M425.6 537.1L435.4 539.4L435.4 304.6L425.6 302.2z" fill="#c5cace" stroke="#c5cace"/><path d="M457 540.3L467.5 538.8L467.5 303.9L457 305.5z" fill="#adb1b5" stroke="#adb1b5"/><path d="M435.4 539.4L446.1 540.6L446.1 305.7L435.4 304.6z" fill="#bec3c7" stroke="#bec3c7"/><path d="M446.1 540.6L457 540.3L457 305.5L446.1 305.7z" fill="#b6babe" stroke="#b6babe"/><path d="M458.1 255.4L460.4 254.3L449.9 248.9L449.8 248.9z" fill="#d1d5da" stroke="#d1d5da"/><path d="M455.2 256.3L458.1 255.4L449.8 248.9L449.8 248.9z" fill="#d2d7dc" stroke="#d2d7dc"/><path d="M442.3 255.8L445.3 256.5L449.7 248.9L449.6 248.9z" fill="#d5dadf" stroke="#d5dadf"/><path d="M452 256.8L455.2 256.3L449.8 248.9L449.7 248.9z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M445.3 256.5L448.6 256.9L449.7 248.9L449.7 248.9z" fill="#d4d9de" stroke="#d4d9de"/><path d="M448.6 256.9L452 256.8L449.7 248.9L449.7 248.9z" fill="#d4d9de" stroke="#d4d9de"/><path d="M476.8 301.2L484.2 297.4L482.5 285.3L475.4 289z" fill="#a1a5a9" stroke="#a1a5a9"/><path d="M465.6 264.9L470 262.7L460.4 254.3L458.1 255.4z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M475.4 289L482.5 285.3L477.6 273.4L471.6 276.5z" fill="#afb3b7" stroke="#afb3b7"/><path d="M471.6 276.5L477.6 273.4L470 262.7L465.6 264.9z" fill="#bcc1c5" stroke="#bcc1c5"/><path d="M460.2 266.6L465.6 264.9L458.1 255.4L455.2 256.3z" fill="#ccd1d6" stroke="#ccd1d6"/><path d="M435.6 265.5L441.3 266.9L445.3 256.5L442.3 255.8z" fill="#d6dadf" stroke="#d6dadf"/><path d="M454 267.5L460.2 266.6L455.2 256.3L452 256.8z" fill="#d0d5da" stroke="#d0d5da"/><path d="M467.5 303.9L476.8 301.2L475.4 289L466.6 291.6z" fill="#aaaeb2" stroke="#aaaeb2"/><path d="M441.3 266.9L447.6 267.6L448.6 256.9L445.3 256.5z" fill="#d5dadf" stroke="#d5dadf"/><path d="M447.6 267.6L454 267.5L452 256.8L448.6 256.9z" fill="#d4d9de" stroke="#d4d9de"/><path d="M425.6 302.2L435.4 304.6L436.1 292.2L426.8 289.9z" fill="#cbd0d5" stroke="#cbd0d5"/><path d="M464.1 278.7L471.6 276.5L465.6 264.9L460.2 266.6z" fill="#c3c7cc" stroke="#c3c7cc"/><path d="M466.6 291.6L475.4 289L471.6 276.5L464.1 278.7z" fill="#b7bbc0" stroke="#b7bbc0"/><path d="M430.2 277.3L438.1 279.2L441.3 266.9L435.6 265.5z" fill="#d5dadf" stroke="#d5dadf"/><path d="M457 305.5L467.5 303.9L466.6 291.6L456.7 293.1z" fill="#b3b7bc" stroke="#b3b7bc"/><path d="M426.8 289.9L436.1 292.2L438.1 279.2L430.2 277.3z" fill="#d4d9de" stroke="#d4d9de"/><path d="M435.4 304.6L446.1 305.7L446.3 293.3L436.1 292.2z" fill="#c4c9ce" stroke="#c4c9ce"/><path d="M455.7 280L464.1 278.7L460.2 266.6L454 267.5z" fill="#c9ced3" stroke="#c9ced3"/><path d="M438.1 279.2L446.8 280.1L447.6 267.6L441.3 266.9z" fill="#d4d9de" stroke="#d4d9de"/><path d="M446.1 305.7L457 305.5L456.7 293.1L446.3 293.3z" fill="#bcc1c5" stroke="#bcc1c5"/><path d="M446.8 280.1L455.7 280L454 267.5L447.6 267.6z" fill="#d0d5da" stroke="#d0d5da"/><path d="M456.7 293.1L466.6 291.6L464.1 278.7L455.7 280z" fill="#bfc4c8" stroke="#bfc4c8"/><path d="M436.1 292.2L446.3 293.3L446.8 280.1L438.1 279.2z" fill="#cfd4d9" stroke="#cfd4d9"/><path d="M446.3 293.3L456.7 293.1L455.7 280L446.8 280.1z" fill="#c7ccd1" stroke="#c7ccd1"/><path d="M449.6 248.9L449.7 248.9L449.7 248.9L449.7 248.9L449.8 248.9L449.8 248.9L449.9 248.9L554 179L554.1 179L554.1 179L554.1 179L554.1 179L554 178.9L554 178.9L250.4 79.1L250.3 79.1L250.3 79.1L250.3 79.1L250.2 79.1L250.2 79.1L250.1 79.1L146 149L145.9 149L145.9 149L145.9 149.1L145.9 149.1L146 149.1L146 149.1z" fill="#d3d8dd"/><path d="M104 184.4L106.1 173.1L108.3 168.3L113.9 158.9L118 155.2L125.6 149.5L230 79.5L234.4 77.3L239.8 75.7L246 74.8L252.4 74.6L258.7 75.3L264.4 76.7L568.3 176.6L573 178.6L576.5 181.2L584.9 187.5L587.6 191.5L593.5 201.4L595.5 212.6L596 217.8L596 452.7L593.6 457.7L588.5 462.3L484.2 532.2L476.8 536L467.5 538.8L457 540.3L446.1 540.6L435.4 539.4L425.6 537.1L121.8 437.2L113.7 433.7L107.8 429.4L104.5 424.4L104 419.3z" fill="none" stroke="#6b7278" stroke-width="1.5"/><clipPath id="c1"><path d="M425.1 216.8L427.7 217.1L430 216.4L442 208.3L442.6 207.1L441.2 206L234.7 138.2L232.1 137.9L229.9 138.6L217.8 146.7L217.2 147.9L218.7 148.9z"/></clipPath><g clip-path="url(#c1)"><path d="M425.1 216.8L427.7 217.1L430 216.4L442 208.3L442.6 207.1L441.2 206L234.7 138.2L232.1 137.9L229.9 138.6L217.8 146.7L217.2 147.9L218.7 148.9z" fill="#393e43"/><path d="M425.1 309.5L427.7 309.8L430 309.1L442 301L442.6 299.8L441.2 298.7L234.7 230.9L232.1 230.6L229.9 231.3L217.8 239.4L217.2 240.6L218.7 241.7z" fill="#4a5056" stroke="#6b7278"/><path d="M234.7 138.2L232.1 137.9L232.1 230.6L234.7 230.9z" fill="#454b51" stroke="#454b51"/><path d="M232.1 137.9L229.9 138.6L229.9 231.3L232.1 230.6z" fill="#3c4146" stroke="#3c4146"/><path d="M229.9 138.6L217.8 146.7L217.8 239.4L229.9 231.3z" fill="#373c40" stroke="#373c40"/><path d="M217.8 146.7L217.8 239.4" fill="none" stroke="#6b7278"/><path d="M217.8 146.7L217.2 147.9L217.2 240.6L217.8 239.4z" fill="#363a3f" stroke="#363a3f"/><path d="M441.2 206L234.7 138.2L234.7 230.9L441.2 298.7z" fill="#494f56" stroke="#494f56"/><path d="M234.7 138.2L234.7 230.9" fill="none" stroke="#6b7278"/><path d="M442.6 207.1L441.2 206L441.2 298.7L442.6 299.8z" fill="#4b5158" stroke="#4b5158"/></g><path d="M425.1 216.8L427.7 217.1L430 216.4L442 208.3L442.6 207.1L441.2 206L234.7 138.2L232.1 137.9L229.9 138.6L217.8 146.7L217.2 147.9L218.7 148.9z" fill="none" stroke="#6b7278"/><clipPath id="c2"><path d="M465.3 189.9L467.9 190.2L470.1 189.5L482.2 181.4L482.8 180.2L481.3 179.1L274.9 111.3L272.3 111L270 111.7L258 119.7L257.4 121L258.8 122z"/></clipPath><g clip-path="url(#c2)"><path d="M465.3 189.9L467.9 190.2L470.1 189.5L482.2 181.4L482.8 180.2L481.3 179.1L274.9 111.3L272.3 111L270 111.7L258 119.7L257.4 121L258.8 122z" fill="#393e43"/><path d="M465.3 282.6L467.9 282.9L470.1 282.2L482.2 274.1L482.8 272.9L481.3 271.8L274.9 204L272.3 203.7L270 204.4L258 212.4L257.4 213.7L258.8 214.7z" fill="#4a5056" stroke="#6b7278"/><path d="M274.9 111.3L272.3 111L272.3 203.7L274.9 204z" fill="#454b51" stroke="#454b51"/><path d="M272.3 111L270 111.7L270 204.4L272.3 203.7z" fill="#3c4146" stroke="#3c4146"/><path d="M270 111.7L258 119.7L258 212.4L270 204.4z" fill="#373c40" stroke="#373c40"/><path d="M258 119.7L258 212.4" fill="none" stroke="#6b7278"/><path d="M258 119.7L257.4 121L257.4 213.7L258 212.4z" fill="#363a3f" stroke="#363a3f"/><path d="M481.3 179.1L274.9 111.3L274.9 204L481.3 271.8z" fill="#494f56" stroke="#494f56"/><path d="M274.9 111.3L274.9 204" fill="none" stroke="#6b7278"/><path d="M482.8 180.2L481.3 179.1L481.3 271.8L482.8 272.9z" fill="#4b5158" stroke="#4b5158"/></g><path d="M465.3 189.9L467.9 190.2L470.1 189.5L482.2 181.4L482.8 180.2L481.3 179.1L274.9 111.3L272.3 111L270 111.7L258 119.7L257.4 121L258.8 122z" fill="none" stroke="#6b7278"/><path d="M127.5 395.8L144.7 401.4L144.7 240.7L127.5 235.1z" fill="#3d444b" stroke="#6b7278"/><path d="M136.1 268.8L124.1 276.9" fill="none" stroke="#3d444b" stroke-width="9"/><ellipse cx="124.1" cy="276.9" rx="21" ry="13" fill="#3d444b" stroke="#22272b" stroke-width="1.5"/><path d="M213.5 417.9L167.6 388.9L213.5 390.1L167.6 361.1L213.5 362.3L167.6 333.3L213.5 334.4L167.6 305.5L213.5 306.6" fill="none" stroke="#1f6fd0" stroke-width="3.4" stroke-dasharray="7 4"/><path d="M156.2 287.8L230.7 312.3L230.7 296.8L156.2 272.3z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6" stroke-dasharray="6 3" fill-opacity="0.8"/><rect x="250.7" y="359.9" width="110.3" height="21" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1.4"/><text x="256.7" y="373.9" font-size="13" fill="#222" text-anchor="start">Zigzag flexure</text><rect x="622" y="432" width="270" height="238" rx="5" fill="#fff" stroke="#b9bec4"/><path d="M650 618L726 618L726 630L650 630z" fill="#d4d9de" stroke="#6b7278"/><path d="M650 486L726 486L726 498L650 498z" fill="#8db9ec" stroke="#1f6fd0"/><path d="M712 618L664 603L712 588L664 573L712 558L664 543L712 528L664 513L712 498" fill="none" stroke="#1f6fd0" stroke-width="3.4"/><text x="688" y="654" font-size="13" fill="#222" text-anchor="middle" font-weight="700">Released</text><path d="M774 618L850 618L850 630L774 630z" fill="#d4d9de" stroke="#6b7278"/><path d="M774 558L850 558L850 570L774 570z" fill="#8db9ec" stroke="#1f6fd0"/><path d="M836 618L788 612L836 606L788 600L836 594L788 588L836 582L788 576L836 570" fill="none" stroke="#1f6fd0" stroke-width="3.4"/><text x="812" y="654" font-size="13" fill="#222" text-anchor="middle" font-weight="700">Compressed</text><path d="M743 486L743 558M748 486L738 486M748 558L738 558" stroke="#444" fill="none"/><rect x="719.5" y="513" width="47.1" height="21" rx="3" fill="#fff"/><text x="743" y="527" font-size="13" fill="#222" text-anchor="middle">30 mm</text></svg>
\ No newline at end of file
```
