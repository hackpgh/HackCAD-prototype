---
id: SCR-LIB-03.CR-1
target: SCR-LIB-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 16659b92340b
to: fb357d9bdc9f
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,99 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/param"
+@Screen(title: "HackCAD", id: "SCR-LIB-03", device: .wide)
+
+MainWindow {
+  MenuBar { Menu("File"); Menu("Edit").disabled(); Menu("View"); Menu("Insert").disabled(); Menu("Project").disabled(); Menu("Help") }
+  VBoxLayout(alignment: .leading, spacing: 14) {
+    VStack(alignment: .leading, spacing: 10) {
+      HStack(spacing: 10) { Text("What are you making?").font(.title) }
+      HStack(spacing: 18) {
+        TypeCard(picture: "shared/type-wood.svg", name: "Woodworking", line: "Boards, joinery and cut lists, in inches")
+        TypeCard(picture: "shared/type-print.svg", name: "3D print", line: "Walls, fits and print checks, in mm", selected: true)
+        TypeCard(picture: "shared/type-elec.svg", name: "Electronics", line: "Boards, wiring and enclosures, in mm")
+        TypeCard(picture: "shared/type-metal.svg", name: "Machining", line: "Cut, drilled and cast parts, in inches")
+      }
+    }
+    
+    HStack(spacing: 12) {
+      Label("Project name"); LineEdit("phone stand").frame(width: 240).state(.focused)
+      Spacer()
+      HStack(spacing: 10) { Label("Units"); RadioButton("Millimetres", checked: true); RadioButton("Inches") }
+      Spacer()
+      HStack(spacing: 6) { Label("Add tool sets"); PushButton("✓ Motion", checked: true); PushButton("+ Electronics"); PushButton("+ CNC toolpaths"); PushButton("+ Casting") }
+      Spacer()
+      PushButton("Create", default: true).frame(width: 110)
+    }
+    Separator()
+    HStack(alignment: .top, spacing: 24) {
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) { Text("Recent").font(.headline); Spacer(); PushButton("Open…") }
+        VStack(spacing: 0) {
+          RecentRow(picture: "shared/part-shelf.svg", name: "bookshelf", folder: "Documents/HackCAD", opened: "Today 14:05")
+          RecentRow(picture: "shared/part-bin.svg", name: "drawer bins", folder: "Documents/HackCAD", opened: "Yesterday")
+          RecentRow(picture: "shared/part-enclosure.svg", name: "night light case", folder: "Documents/HackCAD/lamps", opened: "12 Dec")
+          RecentRow(picture: "shared/part-bracket.svg", name: "camera bracket", folder: "Desktop", opened: "9 Dec")
+          RecentRow(picture: "shared/part-slider.svg", name: "camera slider", folder: "Documents/HackCAD", opened: "2 Dec")
+          RecentRow(picture: "shared/part-toaster.svg", name: "flying toaster", folder: "Documents/HackCAD/toys", opened: "28 Nov")
+          RecentRow(picture: "shared/part-box.svg", name: "battery box", folder: "Documents/HackCAD", opened: "21 Nov")
+          Spacer()
+        }
+        .frame(width: 560, height: 420).background(.surface).border(.separator)
+      }
+      .frame(width: 560)
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) { Text("Templates").font(.headline) }
+        HStack(spacing: 10) {
+          PictureCard(picture: "shared/part-box.svg", name: "Box")
+          PictureCard(picture: "shared/part-enclosure.svg", name: "Enclosure")
+          PictureCard(picture: "shared/part-bracket.svg", name: "Bracket")
+          PictureCard(picture: "shared/part-bin.svg", name: "Storage bin")
+        }
+        
+        HStack(spacing: 10) {
+          Text("Samples").font(.headline)
+          SegmentedControl(items: ["All", "Woodworking", "3D print", "Electronics", "Machining"], selection: "All").frame(width: 415).id("E2"); Callout(2)
+        }
+        .padding(.top, 4)
+        HStack(alignment: .top, spacing: 6) {
+          VStack(alignment: .leading, spacing: 8) {
+            HStack(spacing: 10) {
+              SampleCard(picture: "shared/part-toaster.svg", name: "Flying toaster", owner: "Ana", type: "3D print", moving: true, selected: true)
+              SampleCard(picture: "shared/part-slider.svg", name: "Camera slider", owner: "HackCAD", type: "3D print", moving: true)
+              SampleCard(picture: "shared/part-bin.svg", name: "Gridfinity bins", owner: "HackCAD", type: "3D print")
+            }
+            HStack(spacing: 10) {
+              SampleCard(picture: "SCR-LIB-03/table.svg", name: "Coffee table", owner: "HackCAD", type: "Woodworking", moving: true)
+              SampleCard(picture: "SCR-LIB-03/nightlight.svg", name: "Night light board", owner: "HackCAD", type: "Electronics")
+              SampleCard(picture: "SCR-LIB-03/sideplate.svg", name: "Cast side plate", owner: "HackCAD", type: "Machining")
+            }
+          }
+          .id("E1")
+          Callout(1)
+        }
+      }
+      .frame(width: 510)
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) { Text("New here?").font(.headline) }
+        VStack(alignment: .leading, spacing: 8) {
+          Image("shared/part-stand.svg").resizable().frame(width: 150, height: 96)
+          Text("10-minute tutorial").bold()
+          Text("Make a phone stand").foregroundStyle(.secondary)
+          PushButton("Start")
+        }
+        .padding(10).frame(width: 218).background(.surface).border(.separator).cornerRadius(4)
+        VStack(alignment: .leading, spacing: 6) {
+          HStack(spacing: 8) { Text("Flying toaster").bold(); Spacer(); Callout(3) }
+          Text("Motion study, print plates, pin map")
+          Text("120 × 80 × 95 mm").foregroundStyle(.secondary)
+          Text("Ana").foregroundStyle(.secondary)
+          PushButton("Start from this", default: true)
+        }
+        .padding(10).frame(width: 270).background(.surface).border(.blue).cornerRadius(4).id("E3")
+      }
+    }
+    Spacer()
+  }
+  .padding(24).frame(maxHeight: .infinity)
+}
--- /dev/null
+++ b/nightlight.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 136 70" width="136" height="70" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="136" height="70" fill="#f1f3f5"/><rect x="38" y="10" width="60" height="50" rx="6" fill="#bfe3cb" stroke="#6b7278" stroke-width="1.8"/><g fill="#fff3b0" stroke="#6b7278"><circle cx="52" cy="22" r="4"/><circle cx="68" cy="22" r="4"/><circle cx="84" cy="22" r="4"/></g><rect x="56" y="36" width="24" height="14" fill="#5d646b"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/sideplate.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 136 70" width="136" height="70" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="136" height="70" fill="#f1f3f5"/><path d="M30 62V28l22-18h46l10 14v38z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.8"/><g fill="#fff" stroke="#6b7278" stroke-width="1.6"><circle cx="72" cy="36" r="11"/><circle cx="42" cy="52" r="3.5"/><circle cx="96" cy="52" r="3.5"/><circle cx="90" cy="20" r="3.5"/></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/table.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 136 70" width="136" height="70" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="136" height="70" fill="#f1f3f5"/><g stroke="#6b7278" stroke-width="1.8" fill="#d8cdb8"><path d="M30 12h66v7H30z"/><path d="M22 34h92v7H22zM28 41h7v22h-7zM101 41h7v22h-7z"/></g><path d="M44 34l12-15M84 34l12-15" stroke="#6b7278" stroke-width="2.4"/></svg>
\ No newline at end of file
```
