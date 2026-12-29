---
id: SCR-CAM-06.CR-2
target: SCR-CAM-06
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are"
pins: [definition@0.12.3]
from: 5c7f77266cf8
to: 3b2338a55f68
---

## Clauses

@ E1 edit
~ Space bits | space [-tool-]{+library+} [-library-]{+and the member's own+} | [-Picture, shop-]{+Shop+} name, drawer, type, diameter and [-flutes;-]{+flutes, with a picture;+} filter by type and size{+ above the table+}
@ E2 replace
- All bits | built-in library | The same list for bits that the space does not own, marked "Not in the space"
+ All bits | starter set | The same list for bits that nobody has added, marked "Not in the space"; above it the line that this is the starter set of HackCAD, from the data of the makers, and does not say what the space has
@ E3 replace
- Bit editor | tool | Type, diameter, angle or corner radius, cutting length, reach, shank, flutes, chip load per material, shop name, drawer
+ Bit editor | bit | "Shop name", "Drawer", "The bit is there", "Type", "Cut", the unit of the sizes, "Diameter", angle or corner radius where the type has one, "Cutting length", "Reach", "Shank", "Flutes", and for each material "Chip load", "Depth per pass" and "Spindle speed"; below them where the sizes and speeds come from and when that was read
@ E4 replace
- Job tools | job | The numbers T1, T2 and so on used by this job, with Renumber tools
+ Job tools | job | The numbers of this job, such as T1 1/4 in flat upcut, with "Renumber tools" and, when they have a gap, a line such as "Tool numbers skip from T3 to T5"
@ E5 insert after E4
+ Buttons | bit | Add bit, Remove, Keep in with My library or Space library, Save (Add to library for a bit of the starter set), Close, and Use this bit when the library was opened for a cut; always in view, only E3 scrolls
@ S1 edit
~ state empty: no space library is connected → the built-in bits are shown with "Connect the space library to see what is in the [-drawers"-]{+drawers: Settings, Files, Space folder."+}
@ S3 insert after S2
+ state unreachable: the space folder does not answer → the copy on this computer is shown with its day, or that there is none yet
@ I2 edit
~ Add bit{+ in SCR-CAM-02+} opens the editor with the size and angle that the operation needs already filled in
@ I3 insert after I2
+ A bit of the starter set can be used for a cut only after somebody added it to a library, so that others know that it is there

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -42,2 +42,3 @@
 
+VStack(alignment: .leading, spacing: 10) {
 HStack(alignment: .top, spacing: 18) {
@@ -62,38 +63,57 @@
     HStack(spacing: 8) { Text("All bits").bold(); Callout(2) }.padding(.top, 6)
+    Text("The starter set of HackCAD, from the data of the makers. It does not say what your space has: open a drawer, compare the bit, then add it.").font(.caption).foregroundStyle(.secondary)
     VStack(alignment: .leading, spacing: 0) {
       LibHead(place: "Drawer")
-      LibRow(picture: "SCR-CAM-06/bit-drill.svg", name: "3 mm drill", place: "Not in the space", kind: "Drill", size: "3 mm", flutes: "2")
-      LibRow(picture: "SCR-CAM-06/bit-ball.svg", name: "1/4 in ball", place: "Not in the space", kind: "Ball", size: "1/4 in", flutes: "2")
-      LibRow(picture: "SCR-CAM-06/bit-v90.svg", name: "82° countersink", place: "Not in the space", kind: "Countersink", size: "1/2 in", flutes: "4")
+      LibRow(picture: "SCR-CAM-06/bit-ball.svg", name: "Carbide 3D #202", place: "Not in the space", kind: "Ball", size: "1/4 in", flutes: "2")
+      LibRow(picture: "SCR-CAM-06/bit-small.svg", name: "Carbide 3D #274Z", place: "Not in the space", kind: "Flat, upcut", size: "1/8 in", flutes: "1")
+      LibRow(picture: "SCR-CAM-06/bit-flat.svg", name: "Whiteside RD2075", place: "Not in the space", kind: "Flat, downcut", size: "1/4 in", flutes: "2")
     }
     .border(.separator).id("E2")
-    HStack(spacing: 8) { Text("Job tools").bold(); Callout(4) }.padding(.top, 6)
-    HStack(spacing: 10) {
-      Text("T1 1/4 in flat upcut"); Text("·"); Text("T2 60° V-bit"); Text("·"); Text("T3 1/8 in flat"); Text("·"); Text("T5 90° V-bit")
-      Spacer()
-      PushButton("Renumber tools")
-    }
-    .padding(8).frame(width: 618).background(.surface).border(.separator).id("E4").ref("F-CAM-3.AC5")
   }
   .frame(width: 618)
-  VStack(alignment: .leading, spacing: 10) {
-    HStack(spacing: 8) { Text("1/4 in flat upcut").bold(); Callout(3) }
-    FormLayout {
-      FormRow("Type:") { ComboBox(items: ["Flat, upcut"], currentText: "Flat, upcut") }
-      FormRow("Diameter:") { LineEdit("1/4 in") }
-      FormRow("Corner radius:") { LineEdit("0 in") }
-      FormRow("Cutting length:") { LineEdit("3/4 in") }
-      FormRow("Reach:") { LineEdit("1 in") }
-      FormRow("Shank:") { LineEdit("1/4 in") }
-      FormRow("Flutes:") { SpinBox(value: 2) }
-      FormRow("Chip load, MDF:") { LineEdit("0.0017 in") }
-      FormRow("Chip load, plywood:") { LineEdit("0.0015 in") }
-      FormRow("Chip load, pine:") { LineEdit("0.0020 in") }
-      FormRow("Shop name:") { LineEdit("1/4 in flat upcut") }
-      FormRow("Drawer:") { LineEdit("B3") }
+  HStack(alignment: .top, spacing: 6) {
+    ScrollView {
+      VStack(alignment: .leading, spacing: 10) {
+        Text("1/4 in flat upcut").bold()
+        FormLayout {
+          FormRow("Shop name") { LineEdit("1/4 in flat upcut") }
+          FormRow("Drawer") { LineEdit("B3") }
+          FormRow("") { CheckBox("The bit is there", checked: true) }
+          FormRow("Type") { ComboBox(items: ["Flat"], currentText: "Flat") }
+          FormRow("Cut") { ComboBox(items: ["Upcut"], currentText: "Upcut") }
+          FormRow("Sizes in") { ComboBox(items: ["in"], currentText: "in") }
+          FormRow("Diameter") { LineEdit("1/4") }
+          FormRow("Cutting length") { LineEdit("3/4") }
+          FormRow("Reach") { LineEdit("3/4") }
+          FormRow("Shank") { LineEdit("1/4") }
+          FormRow("Flutes") { SpinBox(value: 3) }
+          FormRow("Numbers for") { ComboBox(items: ["Softwood"], currentText: "Softwood") }
+          FormRow("Chip load") { LineEdit("0.00119") }
+          FormRow("Depth per pass") { LineEdit("0.25") }
+          FormRow("Spindle speed") { LineEdit("21,000") }
+        }
+        Text("Speeds from Carbide 3D, Shapeoko 3 Feeds & Speeds, checked 2026-12-28.").font(.caption).foregroundStyle(.secondary)
+        Text("Nobody has cut with these numbers here yet. Compare the bit in your hand with the sizes above.").font(.caption).foregroundStyle(.secondary)
+      }
     }
-    .id("E3")
-    PushButton("Add bit")
+    .frame(width: 290).id("E3")
+    Callout(3)
   }
-  .frame(width: 290)
+}
+HStack(spacing: 10) {
+  VStack(alignment: .leading, spacing: 4) {
+    Text("T1 1/4 in flat upcut · T2 60° V-bit · T3 1/8 in flat · T5 90° V-bit")
+    Text("Tool numbers skip from T3 to T5").foregroundStyle(.orange)
+  }
+  Spacer()
+  PushButton("Renumber tools")
+}
+.id("E4").ref("F-CAM-3.AC5")
+Callout(4)
+HStack(spacing: 8) {
+  PushButton("Add bit"); PushButton("Remove"); Spacer(); Text("Keep in"); ComboBox(items: ["My library", "Space library"], currentText: "My library").frame(width: 110)
+  PushButton("Save"); PushButton("Close"); PushButton("Use this bit", default: true)
+}
+.id("E5")
+Callout(5)
 }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Lists what is in the drawers, so that a member can match the screen to the bit in their hand.
+
+**As built (#91).** HackCAD does not know which bits a space has. The starter set below the drawers holds bits whose makers publish their sizes and speeds, and it is never shown as owned; a bit moves up when somebody has found it in a drawer and added it. The tools of the job and the buttons stay in view below the lists, because in a long editor nobody would find them. What is typed for a bit and not saved is gone when another one is chosen.
```
