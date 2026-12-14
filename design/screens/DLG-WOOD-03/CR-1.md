---
id: DLG-WOOD-03.CR-1
target: DLG-WOOD-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 1777cf21f391
to: 84e2007e28f7
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/apronl.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 92" width="120" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="120" height="92" fill="#fff"/><rect x="1" y="1" width="118" height="90" fill="#fff" stroke="#9aa1a8"/><path d="M76 78h40v10H76z" fill="none" stroke="#9aa1a8"/><path d="M14 32h92v18H14zM8 36h6v10H8zM106 36h6v10h-6z" stroke="#333" stroke-width="1" fill="none"/><path d="M8 22h104M8 18v8M112 18v8" stroke="#333" stroke-width="1" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/aprons.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 92" width="120" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="120" height="92" fill="#fff"/><rect x="1" y="1" width="118" height="90" fill="#fff" stroke="#9aa1a8"/><path d="M76 78h40v10H76z" fill="none" stroke="#9aa1a8"/><path d="M34 32h52v18H34zM28 36h6v10h-6zM86 36h6v10h-6z" stroke="#333" stroke-width="1" fill="none"/><path d="M28 22h64M28 18v8M92 18v8" stroke="#333" stroke-width="1" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/cutlist.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 92" width="120" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="120" height="92" fill="#fff"/><rect x="1" y="1" width="118" height="90" fill="#fff" stroke="#9aa1a8"/><path d="M76 78h40v10H76z" fill="none" stroke="#9aa1a8"/><path d="M10 14h98" stroke="#333" stroke-width="1" fill="none"/><path d="M10 24h98" stroke="#333" stroke-width="1" fill="none"/><path d="M10 34h98" stroke="#333" stroke-width="1" fill="none"/><path d="M10 44h98" stroke="#333" stroke-width="1" fill="none"/><path d="M10 54h98" stroke="#333" stroke-width="1" fill="none"/><path d="M10 64h98" stroke="#333" stroke-width="1" fill="none"/><path d="M10 14v50M46 14v50M66 14v50M108 14v50" stroke="#333" stroke-width="1" fill="none"/><path d="M10 14h98v10H10z" fill="#d4d9de"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/exploded.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 92" width="120" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="120" height="92" fill="#fff"/><rect x="1" y="1" width="118" height="90" fill="#fff" stroke="#9aa1a8"/><path d="M76 78h40v10H76z" fill="none" stroke="#9aa1a8"/><path d="M20 22l40-12 38 10-40 13z" stroke="#333" stroke-width="1" fill="none"/><path d="M26 42l28 9M64 50l28-9M22 42v30M56 54v30M94 40v30" stroke="#333" stroke-width="1" fill="none" /><path d="M56 34v18M22 24v16M94 22v16" stroke="#1f6fd0" stroke-dasharray="3 2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/joinery.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 92" width="120" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="120" height="92" fill="#fff"/><rect x="1" y="1" width="118" height="90" fill="#fff" stroke="#9aa1a8"/><path d="M76 78h40v10H76z" fill="none" stroke="#9aa1a8"/><path d="M14 12h24v50H14zM26 24h12v24H26zM62 18h46v36H62zM48 24h14v24H48z" stroke="#333" stroke-width="1" fill="none"/><path d="M48 62h14M48 58v8M62 58v8" stroke="#333" stroke-width="1" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/leg.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 92" width="120" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="120" height="92" fill="#fff"/><rect x="1" y="1" width="118" height="90" fill="#fff" stroke="#9aa1a8"/><path d="M76 78h40v10H76z" fill="none" stroke="#9aa1a8"/><path d="M10 34h26l3 4 5-5 4 6 4-2 46 5v-3h5v14h-5v-3l-46 5-4-2-4 6-5-5-3 4H10z" stroke="#333" stroke-width="1" fill="none"/><path d="M6 43h102" stroke="#888" stroke-dasharray="8 2 2 2"/><path d="M10 22h26M36 18v8M10 18v8" stroke="#333" stroke-width="1" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,51 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "Plan set", id: "DLG-WOOD-03", device: .fit, chrome: "windows", window: "dialog")
+
+// A page of the plan set, small.
+struct Thumb: View {
+  var picture: String
+  var name: String
+  var body: some View {
+    VStack(spacing: 3) { Image(picture).frame(width: 120, height: 92); Text(name).font(.caption) }.frame(width: 124)
+  }
+}
+
+// A sheet with its tick and its number of pages.
+struct SheetTick: View {
+  var name: String
+  var on: Bool = true
+  var pages: String = "1 page"
+  var body: some View {
+    HStack { CheckBox(name, checked: on); Spacer(); Text(pages).foregroundStyle(.secondary) }
+  }
+}
+
+VBoxLayout(spacing: 14) {
+  HStack(alignment: .top, spacing: 18) {
+    VStack(alignment: .leading, spacing: 10) {
+      HStack(spacing: 8) { Text("Sheets").bold(); Callout(1) }
+      VStack(alignment: .leading, spacing: 6) {
+        SheetTick(name: "Overall"); SheetTick(name: "Exploded"); SheetTick(name: "Leg"); SheetTick(name: "Long apron"); SheetTick(name: "Short apron")
+        SheetTick(name: "Joinery details"); SheetTick(name: "Cut list"); SheetTick(name: "Sheet layout", on: false)
+      }
+      .padding(8).frame(maxWidth: .infinity).background(.surface).border(.separator).id("E1")
+      HStack(spacing: 8) { Text("1:1 templates").bold(); Callout(3) }
+      SheetTick(name: "Leg", pages: "adds 2 pages").padding(8).background(.surface).border(.separator).id("E3")
+      HStack(spacing: 8) { Text("Paper").bold().frame(width: 44); ComboBox(items: ["Letter", "Tabloid"], currentText: "Letter").frame(width: 110).id("E2"); Callout(2) }
+    }
+    .frame(width: 250)
+    VStack(alignment: .leading, spacing: 10) {
+      HStack(spacing: 8) { Text("Preview").bold(); Callout(4) }
+      VStack(alignment: .leading, spacing: 12) {
+        HStack(spacing: 12) { Thumb(picture: "DLG-WOOD-03/overall.svg", name: "1 Overall"); Thumb(picture: "DLG-WOOD-03/exploded.svg", name: "2 Exploded"); Thumb(picture: "DLG-WOOD-03/leg.svg", name: "3 Leg") }
+        HStack(spacing: 12) { Thumb(picture: "DLG-WOOD-03/apronl.svg", name: "4 Long apron"); Thumb(picture: "DLG-WOOD-03/aprons.svg", name: "5 Short apron"); Thumb(picture: "DLG-WOOD-03/joinery.svg", name: "6 Joinery details") }
+        HStack(spacing: 12) { Thumb(picture: "DLG-WOOD-03/cutlist.svg", name: "7 Cut list"); Thumb(picture: "DLG-WOOD-03/t1.svg", name: "8 Leg 1:1"); Thumb(picture: "DLG-WOOD-03/t2.svg", name: "9 Leg 1:1") }
+      }
+      .padding(12).background(.surface).border(.separator).id("E4")
+    }
+  }
+  HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Export PDF", default: true).id("E5"); Callout(5) }
+}
+.padding(16).frame(width: 740)
--- /dev/null
+++ b/overall.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 92" width="120" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="120" height="92" fill="#fff"/><rect x="1" y="1" width="118" height="90" fill="#fff" stroke="#9aa1a8"/><path d="M76 78h40v10H76z" fill="none" stroke="#9aa1a8"/><path d="M8 14h58v4H8zM12 18v8h50v-8M12 18l1 26h3l2-18M62 18l-1 26h-3l-2-18" stroke="#333" stroke-width="1" fill="none"/><path d="M76 14h34v4H76zM80 18v8h26v-8M80 18l1 26h3l2-18M106 18l-1 26h-3l-2-18" stroke="#333" stroke-width="1" fill="none"/><path d="M8 54h58v26H8z" stroke="#333" stroke-width="1" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/t1.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 92" width="120" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="120" height="92" fill="#fff"/><rect x="1" y="1" width="118" height="90" fill="#fff" stroke="#9aa1a8"/><path d="M76 78h40v10H76z" fill="none" stroke="#9aa1a8"/><path d="M8 32h46l4 4 8-5 6 8 8-2 39 3M8 60h46l4-4 8 5 6-8 8 2 39-3M8 32v28" stroke="#333" stroke-width="1" fill="none"/><path d="M6 46h112" stroke="#888" stroke-dasharray="8 2 2 2"/><path d="M104 2v74" stroke="#1f6fd0" stroke-dasharray="4 3"/><path d="M10 74h10v10H10z" stroke="#333" stroke-width="1" fill="none"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/t2.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 92" width="120" height="92" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="120" height="92" fill="#fff"/><rect x="1" y="1" width="118" height="90" fill="#fff" stroke="#9aa1a8"/><path d="M76 78h40v10H76z" fill="none" stroke="#9aa1a8"/><path d="M1 36l92 4v-2h10v16H93v-2l-92 4" stroke="#333" stroke-width="1" fill="none"/><path d="M1 46h110" stroke="#888" stroke-dasharray="8 2 2 2"/><path d="M16 2v88" stroke="#1f6fd0" stroke-dasharray="4 3"/></svg>
\ No newline at end of file
```
