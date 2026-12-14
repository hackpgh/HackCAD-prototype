---
id: SCR-WOOD-04.CR-1
target: SCR-WOOD-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: b678145f6968
to: b677461b603b
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,66 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "bookshelf — HackCAD", id: "SCR-WOOD-04", device: .wide)
+
+AppWindow(selected: "Nothing selected", hint: "Space plays or pauses the build order · left and right arrows step") tools: {
+  WoodTools(active: "Test fit")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Left side") { WoodChip(process: "cut") }
+        TreeWidgetItem("Right side") { WoodChip(process: "cut") }
+        TreeWidgetItem("Top") { WoodChip(process: "cut") }
+        TreeWidgetItem("Shelf 1") { WoodChip(process: "cut") }
+        TreeWidgetItem("Shelf 2") { WoodChip(process: "cut") }
+        TreeWidgetItem("Bottom") { WoodChip(process: "cut") }
+        TreeWidgetItem("Back panel") { WoodChip(process: "cut") }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  LibraryShelves()
+} viewport: {
+  Viewport(picture: "SCR-WOOD-04/viewport.svg")
+} right: {
+  Label("Test fit")
+  VBoxLayout(spacing: 10) {
+    HStack(spacing: 8) { Text("⚠ 2 places to look at").font(.headline).foregroundStyle(.orange).id("E1"); Callout(1) }
+    HStack(spacing: 8) { Text("Places").bold(); Callout(2) }
+    VStack(alignment: .leading, spacing: 8) {
+      VStack(alignment: .leading, spacing: 5) {
+        Text("Gap 1/16 in · Shelf 2 in Left side")
+        HStack(spacing: 6) { PushButton("Fix fit"); PushButton("Show"); Spacer() }
+      }
+      .padding(8).frame(maxWidth: .infinity).background(.surface).border(.orange).cornerRadius(3)
+      VStack(alignment: .leading, spacing: 5) {
+        Text("Overlap 1/32 in · Shelf 1 in Right side")
+        HStack(spacing: 6) { PushButton("Fix fit"); PushButton("Show"); Spacer() }
+      }
+      .padding(8).frame(maxWidth: .infinity).background(.surface).border(.red).cornerRadius(3)
+    }
+    .id("E2")
+    Separator()
+    HStack(spacing: 8) { Text("Build order").font(.headline); Callout(3) }
+    ListWidget {
+      ListWidgetItem("≡  1  Left side"); ListWidgetItem("≡  2  Bottom"); ListWidgetItem("≡  3  Shelf 2"); ListWidgetItem("≡  4  Shelf 1")
+      ListWidgetItem("≡  5  Top"); ListWidgetItem("≡  6  Right side"); ListWidgetItem("≡  7  Back panel")
+    }
+    .id("E3")
+    HStack(spacing: 8) { Text("Explode").bold(); Callout(4) }
+    VStack(alignment: .leading, spacing: 4) {
+      Slider(value: 0, maximum: 100)
+      HStack { Text("together").font(.caption); Spacer(); Text("apart").font(.caption) }
+      PushButton("▶ Play")
+    }
+    .id("E4")
+    Spacer()
+    HStack(spacing: 8) { PushButton("Print order").id("E5"); Callout(5); Spacer() }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1"); Step(label: "Dado 2"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><g stroke="#6b7278" stroke-width="1.3"><rect x="290" y="56" width="320" height="560" fill="#eceae4"/><rect x="290" y="56" width="20" height="560" fill="#d8cdb8"/><rect x="590" y="56" width="20" height="560" fill="#d8cdb8"/><rect x="304" y="70" width="292" height="16" fill="#e5d8bf"/><rect x="304" y="226" width="292" height="16" fill="#e5d8bf"/><rect x="304" y="386" width="292" height="16" fill="#e5d8bf"/><rect x="304" y="586" width="292" height="16" fill="#e5d8bf"/></g><rect x="304" y="386" width="6" height="16" fill="#f7f8fa" stroke="#6b7278"/><rect x="286" y="372" width="44" height="44" rx="4" fill="#f2b84b" fill-opacity=".25" stroke="#c77700" stroke-width="3"/><defs><pattern id="h" width="7" height="7" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><path d="M0 0v7" stroke="#c92a2a" stroke-width="2.4"/></pattern></defs><rect x="570" y="212" width="44" height="44" rx="4" fill="url(#h)" stroke="#c92a2a" stroke-width="3"/><path d="M286 394L250 394" fill="none" stroke="#c77700"/><rect x="130" y="380" width="120" height="28" rx="3" fill="#fff" stroke="#c77700"/><path d="M138 402l8-14 8 14z" fill="#c77700"/><path d="M146 393v5" stroke="#fff" stroke-width="2"/><text x="160" y="399" text-anchor="start" fill="#222" >Gap 1/16 in</text><path d="M614 234L650 234" fill="none" stroke="#c92a2a"/><rect x="650" y="220" width="144" height="28" rx="3" fill="#fff" stroke="#c92a2a"/><path d="M658 242l8-14 8 14z" fill="#c92a2a"/><path d="M666 233v5" stroke="#fff" stroke-width="2"/><text x="680" y="239" text-anchor="start" fill="#222" >Overlap 1/32 in</text><text x="450" y="238" text-anchor="middle" fill="#222" >Shelf 1</text><text x="450" y="398" text-anchor="middle" fill="#222" >Shelf 2</text><text x="450" y="82" text-anchor="middle" fill="#222" >Top</text><text x="450" y="598" text-anchor="middle" fill="#222" >Bottom</text></svg>
\ No newline at end of file
```
