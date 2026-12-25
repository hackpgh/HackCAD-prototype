---
id: SCR-LIB-03.CR-2
target: SCR-LIB-03
kind: correction
version: pending
date: 2026-12-23
issue: "#60"
summary: "as built (#60): the filter is a row of buttons under the heading, the details stand under the cards without a size, own samples show with Waiting for approval, publishing is under Project"
pins: [definition@0.11.2]
from: fb357d9bdc9f
to: 8ee63d2bfd5c
---

## Clauses

@ E1 edit
~ Sample cards | samples of {+HackCAD, of +}the space and [-of-]{+the+} [-HackCAD-]{+member's own+} | picture (moving for a project with a motion study), title, owner, project [-type.-]{+type; for the space's admin, samples that wait for approval show "Waiting".+}
@ E2 edit
~ Type filter | All, Woodworking, 3D print, Electronics, Machining | All by [-default.-]{+default; a row of buttons under the "Samples" heading.+}
@ E3 edit
~ Sample details | after a click on a [-card-]{+card, under the cards+} |{+ picture, title, description, owner,+} what is included, [-size, owner, -]and "Start from [-this".-]{+this"; for the space's admin on a sample that waits, a reason, "Return" and "Approve".+}
@ S1 edit
~ no samples: "No samples yet · Publish a project from [-Library-]{+Project+} ▸ Publish as sample project".

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -61,4 +61,4 @@
             HStack(spacing: 10) {
-              SampleCard(picture: "shared/part-toaster.svg", name: "Flying toaster", owner: "Ana", type: "3D print", moving: true, selected: true)
-              SampleCard(picture: "shared/part-slider.svg", name: "Camera slider", owner: "HackCAD", type: "3D print", moving: true)
+              SampleCard(picture: "shared/part-toaster.svg", name: "Flying toaster", owner: "Ana", type: "3D print", selected: true)
+              SampleCard(picture: "shared/part-slider.svg", name: "Camera slider", owner: "HackCAD", type: "3D print")
               SampleCard(picture: "shared/part-bin.svg", name: "Gridfinity bins", owner: "HackCAD", type: "3D print")
@@ -66,3 +66,3 @@
             HStack(spacing: 10) {
-              SampleCard(picture: "SCR-LIB-03/table.svg", name: "Coffee table", owner: "HackCAD", type: "Woodworking", moving: true)
+              SampleCard(picture: "SCR-LIB-03/table.svg", name: "Coffee table", owner: "HackCAD", type: "Woodworking")
               SampleCard(picture: "SCR-LIB-03/nightlight.svg", name: "Night light board", owner: "HackCAD", type: "Electronics")
@@ -74,2 +74,13 @@
         }
+        HStack(alignment: .top, spacing: 10) {
+          Image("shared/part-toaster.svg").resizable().frame(width: 106, height: 66)
+          VStack(alignment: .leading, spacing: 3) {
+            HStack(spacing: 8) { Text("Flying toaster").bold(); Spacer(); Callout(3) }
+            Text("A toaster with wings that flap as it flies")
+            Text("Ana").foregroundStyle(.secondary)
+            Text("Print plates, pin map").foregroundStyle(.secondary)
+            PushButton("Start from this", default: true)
+          }
+        }
+        .padding(8).frame(width: 510).background(.surface).border(.blue).cornerRadius(4).id("E3")
       }
@@ -85,10 +96,2 @@
         .padding(10).frame(width: 218).background(.surface).border(.separator).cornerRadius(4)
-        VStack(alignment: .leading, spacing: 6) {
-          HStack(spacing: 8) { Text("Flying toaster").bold(); Spacer(); Callout(3) }
-          Text("Motion study, print plates, pin map")
-          Text("120 × 80 × 95 mm").foregroundStyle(.secondary)
-          Text("Ana").foregroundStyle(.secondary)
-          PushButton("Start from this", default: true)
-        }
-        .padding(10).frame(width: 270).background(.surface).border(.blue).cornerRadius(4).id("E3")
       }
```
