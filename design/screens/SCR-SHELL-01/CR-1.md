---
id: SCR-SHELL-01.CR-1
target: SCR-SHELL-01
kind: revision
version: 0.3.1
date: 2026-12-14
summary: Mockup added
pins: [definition@0.3.0]
from: 11f0b76cd00a
to: 69ead00012f3
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,76 @@
+import QtWidgets
+import "hackcad/shell"
+@Screen(title: "HackCAD", id: "SCR-SHELL-01", device: .wide)
+
+MainWindow {
+  MenuBar { Menu("File"); Menu("Edit").disabled(); Menu("View"); Menu("Insert").disabled(); Menu("Project").disabled(); Menu("Help") }
+  VBoxLayout(alignment: .leading, spacing: 14) {
+    VStack(alignment: .leading, spacing: 10) {
+      HStack(spacing: 10) { Text("What are you making?").font(.title); Callout(1) }
+      HStack(spacing: 18) {
+        TypeCard(picture: "shared/type-wood.svg", name: "Woodworking", line: "Boards, joinery and cut lists, in inches")
+        TypeCard(picture: "shared/type-print.svg", name: "3D print", line: "Walls, fits and print checks, in mm", selected: true)
+        TypeCard(picture: "shared/type-elec.svg", name: "Electronics", line: "Boards, wiring and enclosures, in mm")
+        TypeCard(picture: "shared/type-metal.svg", name: "Machining", line: "Cut, drilled and cast parts, in inches")
+      }
+    }
+    .id("E1").ref("F-TYPE-1.AC1")
+    HStack(spacing: 12) {
+      Label("Project name"); LineEdit("phone stand").frame(width: 240).state(.focused).id("E2"); Callout(2)
+      Spacer()
+      HStack(spacing: 10) { Label("Units"); RadioButton("Millimetres", checked: true); RadioButton("Inches") }.id("E3"); Callout(3)
+      Spacer()
+      HStack(spacing: 6) { Label("Add tool sets"); PushButton("✓ Motion", checked: true); PushButton("+ Electronics"); PushButton("+ CNC toolpaths"); PushButton("+ Casting") }.id("E4"); Callout(4)
+      Spacer()
+      PushButton("Create", default: true).frame(width: 110).id("E5").ref("F-TYPE-1.AC2"); Callout(5)
+    }
+    Separator()
+    HStack(alignment: .top, spacing: 24) {
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) { Text("Recent").font(.headline); Callout(6); Spacer(); PushButton("Open…").id("E7"); Callout(7) }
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
+        .frame(width: 560, height: 420).background(.surface).border(.separator).id("E6").ref("F-APP-1.AC6")
+      }
+      .frame(width: 560)
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) { Text("Templates").font(.headline); Callout(8) }
+        HStack(spacing: 10) {
+          PictureCard(picture: "shared/part-box.svg", name: "Box")
+          PictureCard(picture: "shared/part-enclosure.svg", name: "Enclosure")
+          PictureCard(picture: "shared/part-bracket.svg", name: "Bracket")
+          PictureCard(picture: "shared/part-bin.svg", name: "Storage bin")
+        }
+        .id("E8")
+        HStack(spacing: 8) { Text("Samples").font(.headline); Callout(9) }.padding(.top, 8)
+        HStack(spacing: 10) {
+          PictureCard(picture: "shared/part-toaster.svg", name: "Flying toaster", note: "3D print, motion", width: 150)
+          PictureCard(picture: "shared/part-slider.svg", name: "Camera slider", note: "3D print, motion", width: 150)
+          PictureCard(picture: "shared/part-bin.svg", name: "Gridfinity bins", note: "3D print", width: 150)
+        }
+        .id("E9")
+      }
+      .frame(width: 510)
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) { Text("New here?").font(.headline); Callout(10) }
+        VStack(alignment: .leading, spacing: 8) {
+          Image("shared/part-stand.svg").resizable().frame(width: 196, height: 126)
+          Text("10-minute tutorial").bold()
+          Text("Make a phone stand").foregroundStyle(.secondary)
+          PushButton("Start")
+        }
+        .padding(10).frame(width: 218).background(.surface).border(.separator).cornerRadius(4).id("E10")
+      }
+    }
+    Spacer()
+  }
+  .padding(24).frame(maxHeight: .infinity)
+}
```
