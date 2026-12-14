---
id: SCR-MODEL-02.CR-1
target: SCR-MODEL-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 74a0c752f06e
to: 07b86c05be61
---

## Clauses

@ E9 edit
~ Context menu | on a step | Edit, Rename, Suppress / Switch on, {+Only when (SCR-PARAM-04), +}Roll back to here, Delete.

## Files

```diff
--- /dev/null
+++ b/chamfer.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 110" width="160" height="110" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="160" height="110" fill="#f1f3f5"/><path d="M101.2 66.1L21.6 39.9L58.8 15L138.4 41.2z" fill="#d4d7db" stroke="#d4d7db"/><path d="M101.2 66.1L21.6 39.9M58.8 15L138.4 41.2M101.2 66.1L138.4 41.2M21.6 39.9L58.8 15" fill="none" stroke="#9aa1a8"/><path d="M101.2 109L101.2 66.1L138.4 41.2L138.4 84.1z" fill="#97999c" stroke="#97999c"/><path d="M101.2 109L101.2 66.1M138.4 41.2L138.4 84.1M101.2 109L138.4 84.1M101.2 66.1L138.4 41.2" fill="none" stroke="#9aa1a8"/><path d="M21.6 82.8L101.2 109L101.2 66.1L21.6 39.9z" fill="#c9cccf" stroke="#9aa1a8"/><path d="M21.6 39.9L101.2 66.1L138.4 41.2L58.8 15z" fill="#e0e2e5" stroke="#9aa1a8"/><clipPath id="c1"><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z"/></clipPath><g clip-path="url(#c1)"><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z" fill="#848688"/><path d="M26.1 79.6L100.4 104L133.9 81.6L59.6 57.2z" fill="#aaadb0" stroke="#9aa1a8"/><path d="M59.6 17.1L26.1 39.5L26.1 79.6L59.6 57.2z" fill="#7f8183" stroke="#7f8183"/><path d="M26.1 39.5L26.1 79.6" fill="none" stroke="#9aa1a8"/><path d="M133.9 41.5L59.6 17.1L59.6 57.2L133.9 81.6z" fill="#a9abae" stroke="#a9abae"/><path d="M59.6 17.1L59.6 57.2" fill="none" stroke="#9aa1a8"/></g><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z" fill="none" stroke="#9aa1a8"/><path d="M122.8 77.4L122.7 76.4L122.5 75.6L122.1 75L121.7 74.6L121.1 74.4L120.5 74.5L119.8 74.8L119.1 75.4L118.5 76.1L118 77L117.5 78.1L117.1 79.2L116.9 80.3L116.8 81.4L116.9 82.3L117.1 83.2L117.5 83.8L118 84.2L118.5 84.4L119.1 84.3L119.8 84L120.5 83.4L121.1 82.6L121.7 81.7L122.1 80.7L122.5 79.6L122.7 78.5z" fill="#6d747b" stroke="#9aa1a8"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/extrude.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 110" width="160" height="110" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="160" height="110" fill="#f1f3f5"/><path d="M101.2 66.1L21.6 39.9L58.8 15L138.4 41.2z" fill="#f5b27a" stroke="#f5b27a"/><path d="M101.2 66.1L21.6 39.9M58.8 15L138.4 41.2M101.2 66.1L138.4 41.2M21.6 39.9L58.8 15" fill="none" stroke="#e8730c"/><path d="M101.2 109L101.2 66.1L138.4 41.2L138.4 84.1z" fill="#ae7e56" stroke="#ae7e56"/><path d="M101.2 109L101.2 66.1M138.4 41.2L138.4 84.1M101.2 109L138.4 84.1M101.2 66.1L138.4 41.2" fill="none" stroke="#e8730c"/><path d="M21.6 82.8L101.2 109L101.2 66.1L21.6 39.9z" fill="#e8a873" stroke="#e8730c"/><path d="M21.6 39.9L101.2 66.1L138.4 41.2L58.8 15z" fill="#f6b27a" stroke="#e8730c"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/fillet.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 110" width="160" height="110" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="160" height="110" fill="#f1f3f5"/><path d="M101.2 66.1L21.6 39.9L58.8 15L138.4 41.2z" fill="#d4d7db" stroke="#d4d7db"/><path d="M101.2 66.1L21.6 39.9M58.8 15L138.4 41.2M101.2 66.1L138.4 41.2M21.6 39.9L58.8 15" fill="none" stroke="#9aa1a8"/><path d="M101.2 109L101.2 66.1L138.4 41.2L138.4 84.1z" fill="#97999c" stroke="#97999c"/><path d="M101.2 109L101.2 66.1M138.4 41.2L138.4 84.1M101.2 109L138.4 84.1M101.2 66.1L138.4 41.2" fill="none" stroke="#9aa1a8"/><path d="M21.6 82.8L101.2 109L101.2 66.1L21.6 39.9z" fill="#c9cccf" stroke="#9aa1a8"/><path d="M21.6 39.9L101.2 66.1L138.4 41.2L58.8 15z" fill="#e0e2e5" stroke="#9aa1a8"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/hole.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 110" width="160" height="110" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="160" height="110" fill="#f1f3f5"/><path d="M101.2 66.1L21.6 39.9L58.8 15L138.4 41.2z" fill="#9cc3ed" stroke="#9cc3ed"/><path d="M101.2 66.1L21.6 39.9M58.8 15L138.4 41.2M101.2 66.1L138.4 41.2M21.6 39.9L58.8 15" fill="none" stroke="#6b7278"/><path d="M101.2 109L101.2 66.1L138.4 41.2L138.4 84.1z" fill="#6f8aa9" stroke="#6f8aa9"/><path d="M101.2 109L101.2 66.1M138.4 41.2L138.4 84.1M101.2 109L138.4 84.1M101.2 66.1L138.4 41.2" fill="none" stroke="#6b7278"/><path d="M21.6 82.8L101.2 109L101.2 66.1L21.6 39.9z" fill="#93b8e0" stroke="#6b7278"/><path d="M21.6 39.9L101.2 66.1L138.4 41.2L58.8 15z" fill="#b5d2f2" stroke="#6b7278"/><clipPath id="c1"><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z"/></clipPath><g clip-path="url(#c1)"><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z" fill="#617994"/><path d="M26.1 79.6L100.4 104L133.9 81.6L59.6 57.2z" fill="#7d9cbe" stroke="#6b7278"/><path d="M59.6 17.1L26.1 39.5L26.1 79.6L59.6 57.2z" fill="#5d748e" stroke="#5d748e"/><path d="M26.1 39.5L26.1 79.6" fill="none" stroke="#6b7278"/><path d="M133.9 41.5L59.6 17.1L59.6 57.2L133.9 81.6z" fill="#7c9abd" stroke="#7c9abd"/><path d="M59.6 17.1L59.6 57.2" fill="none" stroke="#6b7278"/></g><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z" fill="none" stroke="#6b7278"/><path d="M122.8 77.4L122.7 76.4L122.5 75.6L122.1 75L121.7 74.6L121.1 74.4L120.5 74.5L119.8 74.8L119.1 75.4L118.5 76.1L118 77L117.5 78.1L117.1 79.2L116.9 80.3L116.8 81.4L116.9 82.3L117.1 83.2L117.5 83.8L118 84.2L118.5 84.4L119.1 84.3L119.8 84L120.5 83.4L121.1 82.6L121.7 81.7L122.1 80.7L122.5 79.6L122.7 78.5z" fill="#4a5560" stroke="#e8730c" stroke-width="2.4"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,60 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/model"
+@Screen(title: "parts-tray — HackCAD", id: "SCR-MODEL-02", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", hint: "Click the step to roll back to it") tools: {
+  ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Revolve"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Shell"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
+} left: {
+  LeftPanel {
+    TreeWidgetItem("⚠ Tray", expanded: true) {
+      TreeWidgetItem("Tray body") { ProcessChip(process: "print"); Image(systemName: "eye") }
+      TreeWidgetItem("Sketch 1") { Image(systemName: "eye.slash") }
+    }
+  }
+} viewport: {
+  ZStack(alignment: .bottomLeading) {
+    ZStack(alignment: .bottomTrailing) {
+      ModelView(picture: "SCR-MODEL-02/viewport.svg", cube: "shared/cube-iso.svg", height: 548)
+      VStack(alignment: .trailing, spacing: 8) {
+        HStack(alignment: .top, spacing: 6) {
+          Callout(6)
+          FloatCard(width: 222) {
+            Image("SCR-MODEL-02/preview.svg").resizable().frame(width: 200, height: 138)
+            Text("Step 4 of 7 · Shell 1").bold()
+            Text("wall 2 mm").foregroundStyle(.secondary)
+            PushButton("Split view (V)")
+            Text("Click the step to roll back to it").font(.caption).foregroundStyle(.secondary)
+          }
+          .id("E6")
+        }
+        Text("1 free").font(.caption).padding(.horizontal, 10).padding(.vertical, 3).background(.surface).border(.separator).cornerRadius(9)
+      }
+      .padding(10)
+    }
+    HStack(alignment: .top, spacing: 6) {
+      FloatCard(width: 142) {
+        Text("Edit"); Text("Rename"); Text("Switch on"); Text("Only when"); Text("Roll back to here"); Divider(); Text("Delete")
+      }
+      .id("E9")
+      Callout(9)
+    }
+    .padding(.leading, 112).padding(.bottom, 4)
+  }
+} right: {
+  ToolPanel(title: "Properties") fields: { Text("Select something to see its settings").foregroundStyle(.secondary) } buttons: { Label("") }
+} history: {
+  StepPicture(name: "Sketch 1", value: "outline 60 × 40") picture: { Image("SCR-MODEL-02/sketch.svg").resizable().frame(width: 130, height: 86).id("E2") } mark: { Callout(2); Circle().fill(.blue).frame(width: 9, height: 9).id("E5"); Callout(5) }
+  StepPicture(name: "Extrude 1", value: "height = 30") picture: { Image("SCR-MODEL-02/extrude.svg").resizable().frame(width: 130, height: 86) } mark: { Callout(1) }.id("E1")
+  StepPicture(name: "Fillet 1", value: "r_top = 8", state: "off") picture: { Image("SCR-MODEL-02/fillet.svg").resizable().frame(width: 130, height: 86) } mark: { Callout(4) }.id("E4")
+  StepPicture(name: "Shell 1", value: "wall = 2", state: "hover") picture: { Image("SCR-MODEL-02/shell.svg").resizable().frame(width: 130, height: 86) } mark: { Label("") }
+  StepPicture(name: "Hole 1", value: "M3, side") picture: { Image("SCR-MODEL-02/hole.svg").resizable().frame(width: 130, height: 86) } mark: { Image(systemName: "link").id("E8"); Callout(8) }
+  StepPicture(name: "Pattern 1", value: "spacing = 8", state: "failed") picture: { Image("SCR-MODEL-02/pattern.svg").resizable().frame(width: 130, height: 86) } mark: { Image(systemName: "link"); Link("Fix", destination: "#") }
+  ZStack {
+    StepPicture(name: "Chamfer 1", value: "1 mm", state: "pending") picture: { Image("SCR-MODEL-02/chamfer.svg").resizable().frame(width: 130, height: 86) } mark: { Label("") }
+    Image("SCR-MODEL-02/notbuilt.svg").resizable().frame(width: 142, height: 144)
+  }
+  VStack(spacing: 4) { Callout(3); VStack(spacing: 0) { Text("▶").foregroundStyle(.blue); Rectangle().fill(.blue).frame(width: 4, height: 96) }.id("E3") }.padding(.horizontal, 6)
+  Spacer()
+  VStack(spacing: 6) { ToolButton("Hide pictures", checked: true).id("E7"); Callout(7) }
+}
--- /dev/null
+++ b/notbuilt.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 150 160" width="150" height="160" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect x="1" y="1" width="148" height="158" rx="4" fill="none" stroke="#8a9097" stroke-width="1.5" stroke-dasharray="6 4"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/pattern.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 110" width="160" height="110" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="160" height="110" fill="#f1f3f5"/><path d="M101.2 66.1L21.6 39.9L58.8 15L138.4 41.2z" fill="#d4d7db" stroke="#d4d7db"/><path d="M101.2 66.1L21.6 39.9M58.8 15L138.4 41.2M101.2 66.1L138.4 41.2M21.6 39.9L58.8 15" fill="none" stroke="#9aa1a8"/><path d="M101.2 109L101.2 66.1L138.4 41.2L138.4 84.1z" fill="#97999c" stroke="#97999c"/><path d="M101.2 109L101.2 66.1M138.4 41.2L138.4 84.1M101.2 109L138.4 84.1M101.2 66.1L138.4 41.2" fill="none" stroke="#9aa1a8"/><path d="M21.6 82.8L101.2 109L101.2 66.1L21.6 39.9z" fill="#c9cccf" stroke="#9aa1a8"/><path d="M21.6 39.9L101.2 66.1L138.4 41.2L58.8 15z" fill="#e0e2e5" stroke="#9aa1a8"/><clipPath id="c1"><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z"/></clipPath><g clip-path="url(#c1)"><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z" fill="#848688"/><path d="M26.1 79.6L100.4 104L133.9 81.6L59.6 57.2z" fill="#aaadb0" stroke="#9aa1a8"/><path d="M59.6 17.1L26.1 39.5L26.1 79.6L59.6 57.2z" fill="#7f8183" stroke="#7f8183"/><path d="M26.1 39.5L26.1 79.6" fill="none" stroke="#9aa1a8"/><path d="M133.9 41.5L59.6 17.1L59.6 57.2L133.9 81.6z" fill="#a9abae" stroke="#a9abae"/><path d="M59.6 17.1L59.6 57.2" fill="none" stroke="#9aa1a8"/></g><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z" fill="none" stroke="#9aa1a8"/><path d="M122.8 77.4L122.7 76.4L122.5 75.6L122.1 75L121.7 74.6L121.1 74.4L120.5 74.5L119.8 74.8L119.1 75.4L118.5 76.1L118 77L117.5 78.1L117.1 79.2L116.9 80.3L116.8 81.4L116.9 82.3L117.1 83.2L117.5 83.8L118 84.2L118.5 84.4L119.1 84.3L119.8 84L120.5 83.4L121.1 82.6L121.7 81.7L122.1 80.7L122.5 79.6L122.7 78.5z" fill="#6d747b" stroke="#9aa1a8"/><path d="M115.4 82.4L115.3 81.4L115.1 80.6L114.7 79.9L114.2 79.5L113.7 79.4L113 79.5L112.4 79.8L111.7 80.3L111.1 81.1L110.5 82L110.1 83.1L109.7 84.2L109.5 85.3L109.4 86.4L109.5 87.3L109.7 88.1L110.1 88.8L110.5 89.2L111.1 89.4L111.7 89.3L112.4 88.9L113 88.4L113.7 87.6L114.2 86.7L114.7 85.7L115.1 84.6L115.3 83.4z" fill="#b8bdc3" stroke="#9aa1a8"/><path d="M130.2 72.4L130.1 71.4L129.9 70.6L129.6 70L129.1 69.6L128.5 69.4L127.9 69.5L127.2 69.8L126.6 70.4L126 71.1L125.4 72.1L124.9 73.1L124.6 74.2L124.3 75.3L124.3 76.4L124.3 77.4L124.6 78.2L124.9 78.8L125.4 79.2L126 79.4L126.6 79.3L127.2 79L127.9 78.4L128.5 77.7L129.1 76.7L129.6 75.7L129.9 74.6L130.1 73.5z" fill="#b8bdc3" stroke="#9aa1a8"/><path d="M22 12L138 98M138 12L22 98" stroke="#d92d20" stroke-width="3"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/preview.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 200 138" width="200" height="138" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="200" height="138" fill="#f1f3f5"/><path d="M127.5 81.3L24.3 47.4L72.5 15.1L175.7 49z" fill="#9cc3ed" stroke="#9cc3ed"/><path d="M127.5 81.3L24.3 47.4M72.5 15.1L175.7 49M127.5 81.3L175.7 49M24.3 47.4L72.5 15.1" fill="none" stroke="#6b7278"/><path d="M127.5 136.9L127.5 81.3L175.7 49L175.7 104.6z" fill="#6f8aa9" stroke="#6f8aa9"/><path d="M127.5 136.9L127.5 81.3M175.7 49L175.7 104.6M127.5 136.9L175.7 104.6M127.5 81.3L175.7 49" fill="none" stroke="#6b7278"/><path d="M24.3 103L127.5 136.9L127.5 81.3L24.3 47.4z" fill="#93b8e0" stroke="#6b7278"/><path d="M24.3 47.4L127.5 81.3L175.7 49L72.5 15.1z" fill="#b5d2f2" stroke="#6b7278"/><clipPath id="c1"><path d="M30.2 46.9L126.5 78.6L169.8 49.5L73.5 17.8z"/></clipPath><g clip-path="url(#c1)"><path d="M30.2 46.9L126.5 78.6L169.8 49.5L73.5 17.8z" fill="#996e4c"/><path d="M30.2 98.8L126.5 130.5L169.8 101.4L73.5 69.7z" fill="#c58e62" stroke="#e8730c"/><path d="M73.5 17.8L30.2 46.9L30.2 98.8L73.5 69.7z" fill="#936a49" stroke="#936a49"/><path d="M30.2 46.9L30.2 98.8" fill="none" stroke="#e8730c"/><path d="M169.8 49.5L73.5 17.8L73.5 69.7L169.8 101.4z" fill="#c38d61" stroke="#c38d61"/><path d="M73.5 17.8L73.5 69.7" fill="none" stroke="#e8730c"/></g><path d="M30.2 46.9L126.5 78.6L169.8 49.5L73.5 17.8z" fill="none" stroke="#e8730c"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/shell.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 110" width="160" height="110" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="160" height="110" fill="#f1f3f5"/><path d="M101.2 66.1L21.6 39.9L58.8 15L138.4 41.2z" fill="#9cc3ed" stroke="#9cc3ed"/><path d="M101.2 66.1L21.6 39.9M58.8 15L138.4 41.2M101.2 66.1L138.4 41.2M21.6 39.9L58.8 15" fill="none" stroke="#6b7278"/><path d="M101.2 109L101.2 66.1L138.4 41.2L138.4 84.1z" fill="#6f8aa9" stroke="#6f8aa9"/><path d="M101.2 109L101.2 66.1M138.4 41.2L138.4 84.1M101.2 109L138.4 84.1M101.2 66.1L138.4 41.2" fill="none" stroke="#6b7278"/><path d="M21.6 82.8L101.2 109L101.2 66.1L21.6 39.9z" fill="#93b8e0" stroke="#6b7278"/><path d="M21.6 39.9L101.2 66.1L138.4 41.2L58.8 15z" fill="#b5d2f2" stroke="#6b7278"/><clipPath id="c1"><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z"/></clipPath><g clip-path="url(#c1)"><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z" fill="#996e4c"/><path d="M26.1 79.6L100.4 104L133.9 81.6L59.6 57.2z" fill="#c58e62" stroke="#e8730c"/><path d="M59.6 17.1L26.1 39.5L26.1 79.6L59.6 57.2z" fill="#936a49" stroke="#936a49"/><path d="M26.1 39.5L26.1 79.6" fill="none" stroke="#e8730c"/><path d="M133.9 41.5L59.6 17.1L59.6 57.2L133.9 81.6z" fill="#c38d61" stroke="#c38d61"/><path d="M59.6 17.1L59.6 57.2" fill="none" stroke="#e8730c"/></g><path d="M26.1 39.5L100.4 64L133.9 41.5L59.6 17.1z" fill="none" stroke="#e8730c"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/sketch.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 110" width="160" height="110" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="160" height="110" fill="#f1f3f5"/><path d="M21.6 82.8L101.2 109L138.4 84.1L58.8 57.9z" fill="#fbd9b8" stroke="#e8730c" stroke-width="1.6"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 548" width="904" height="548" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="904" height="548" fill="#f7f8fa"/><path d="M473.4 219.1L198.1 128.7L326.6 42.5L601.9 133z" fill="#9cc3ed" stroke="#9cc3ed"/><path d="M473.4 219.1L198.1 128.7M326.6 42.5L601.9 133M473.4 219.1L601.9 133M198.1 128.7L326.6 42.5" fill="none" stroke="#6b7278"/><path d="M473.4 367.5L473.4 219.1L601.9 133L601.9 281.3z" fill="#6f8aa9" stroke="#6f8aa9"/><path d="M473.4 367.5L473.4 219.1M601.9 133L601.9 281.3M473.4 367.5L601.9 281.3M473.4 219.1L601.9 133" fill="none" stroke="#6b7278"/><path d="M198.1 277L473.4 367.5L473.4 219.1L198.1 128.7z" fill="#93b8e0" stroke="#6b7278"/><path d="M198.1 128.7L473.4 219.1L601.9 133L326.6 42.5z" fill="#b5d2f2" stroke="#6b7278"/><clipPath id="c1"><path d="M213.7 127.4L470.6 211.8L586.3 134.3L329.4 49.8z"/></clipPath><g clip-path="url(#c1)"><path d="M213.7 127.4L470.6 211.8L586.3 134.3L329.4 49.8z" fill="#617994"/><path d="M213.7 265.8L470.6 350.3L586.3 272.7L329.4 188.3z" fill="#7d9cbe" stroke="#6b7278"/><path d="M329.4 49.8L213.7 127.4L213.7 265.8L329.4 188.3z" fill="#5d748e" stroke="#5d748e"/><path d="M213.7 127.4L213.7 265.8" fill="none" stroke="#6b7278"/><path d="M586.3 134.3L329.4 49.8L329.4 188.3L586.3 272.7z" fill="#7c9abd" stroke="#7c9abd"/><path d="M329.4 49.8L329.4 188.3" fill="none" stroke="#6b7278"/></g><path d="M213.7 127.4L470.6 211.8L586.3 134.3L329.4 49.8z" fill="none" stroke="#6b7278"/><path d="M547.9 258.2L547.6 254.8L546.9 252L545.7 249.8L544 248.4L542.1 247.8L539.9 248.1L537.6 249.2L535.3 251.2L533.2 253.8L531.2 257L529.6 260.6L528.4 264.4L527.6 268.3L527.3 272L527.6 275.3L528.4 278.1L529.6 280.3L531.2 281.7L533.2 282.3L535.3 282L537.6 280.9L539.9 279L542.1 276.3L544 273.1L545.7 269.5L546.9 265.7L547.6 261.9z" fill="#4a5560" stroke="#6b7278"/></svg>
\ No newline at end of file
```
