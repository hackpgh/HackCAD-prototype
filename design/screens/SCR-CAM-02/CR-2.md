---
id: SCR-CAM-02.CR-2
target: SCR-CAM-02
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are"
pins: [definition@0.12.3]
from: 3e98c55ac446
to: 1382c401713c
---

## Clauses

@ meta.serves
- [F-CAM-2, F-CAM-3 (E3 E4 E5 E6 S2), F-CAM-7 (E8)]
+ [F-CAM-2, F-CAM-3 (E3 E4 E5 E6 E9 S2 S4), F-CAM-7 (E8)]
@ E1 replace
- Name and explanation | operation type | Such as "Bore: widens a hole to an exact size by circling inside it"
+ Name and kind of cut | operation | The first field chooses the kind and the second gives it a name, which is such as "Pocket" until one is typed; one line below explains the kind in plain words, such as clearing a closed shape down to a flat floor
@ E2 edit
~ [-Shape,-]{+What+} [-side-]{+the cut asks+} and{+ its+} depth | [-model feature-]{+operation+} | [-Read-]{+The depth, and for each kind what its bit has to do: narrowest place, inside corner, hole, screw head, angle or line width. They are typed; from the issues of the toolpaths on they come+} from the model, shown in purple if from a [-parameter;-]{+parameter,+} a typed value [-replaces-]{+replacing+} [-it-]{+the model's+} for this operation [-and shows-]{+with+} Reset to model
@ E3 edit
~ Recommended bit | tool library | Picture, shop name [-and drawer, -]such as "1/4 in flat [-upcut-]{+upcut", and below it drawer and kind, such as "B3+} · [-drawer-]{+1/4+} [-B3",-]{+in flat upcut",+} with [-Use-]{+"Use+} this [-tool-]{+tool"+} and [-Choose-]{+"Choose+} [-another-]{+another"+}
@ E4 edit
~ Why line | recommendation | One [-line,-]{+sentence that names the limit that decided,+} such as [-"Fits-]{+"It is+} the{+ largest bit that fits the narrowest place,+} 3/4 in [-slot,-]{+wide,+} and [-clears-]{+it reaches the depth of 3/8 in; upcut flutes lift the+} chips [-upwards"-]{+out."+}
@ E5 replace
- Feeds | presets | Gentle, Normal and Fast, with spindle speed, feed, plunge and chip load always shown and editable; a capped value says "Limited by the machine"
+ How fast | presets, bit, material and machine | "Gentle", "Normal" and "Fast", and below them always shown and editable: spindle speed, feed, plunge feed and depth per pass, with the number of passes and the chip load; a value held back says "Limited by the machine" and which; a number that nobody published is asked for; below them where the numbers come from, and that nobody has cut with them yet
@ E6 edit
~ Missing bit card | recommendation | "No 82° countersink {+at least 0.385 in wide +}in the space [-library.-]{+library.",+} [-A-]{+for each bit that could stand in its effect, such as "A+} 90° V-bit leaves the screw head about 0.01 in [-proud."-]{+proud.",+} with [-Use-]{+"Use+} 90° V-bit [-(marked-]{+·+} Safe [-choice)-]{+choice",+} and [-Add-]{+"Add+} [-bit-]{+bit"+}
@ E7 edit
~ Tabs | contour only | On, number, width and height; tabs can be dragged along the [-outline-]{+outline. Not built yet (#92)+}
@ E8 edit
~ Cannot reach | geometry and bit | Amber line and marks in the viewport where the bit does not fit, with Use a smaller [-bit-]{+bit. Not built yet (#92)+}
@ E9 insert after E8
+ Material | job | What the bit cuts, for all cuts of the job: as the stock, or one of the materials that the bits have numbers for; without one there is no feed
@ E10 insert after E9
+ OK and Cancel | operation | Add cut for a new one, Save for one that exists, and Cancel; an operation can be kept without a bit and then needs one
@ S1 edit
~ state ready: a bit is chosen and the path is made → path drawn and time for this operation [-shown-]{+shown; the path comes with #92+}
@ S4 insert after S3
+ state no published number: the bit has no chip load for the material → no feed is shown and the panel asks for the chip load; without a published depth it asks for a depth and says to start shallow
@ I1 edit
~ entry: [-click-]{+Plan a cut, or+} an [-operation,-]{+operation of the setup list opened by double-click, Enter+} or [-add-]{+its+} [-one-]{+menu;+} from{+ #92 on also a tool of+} the toolbar with geometry selected
@ I3 edit
~ After a substitution, "Tool numbers skip from T4 to T6" offers Renumber tools{+ in the job list+}
@ I4 insert after I3
+ Another preset takes the typed numbers away; an emptied number is worked out again; one that the machine cannot do is refused with its limit, and the last one stays
@ I5 insert after I4
+ Choose another and Add bit open SCR-CAM-06; Add bit with the sizes that the cut needs filled in

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -8,9 +8,19 @@
   VStack(alignment: .leading, spacing: 10) {
-    HStack(spacing: 6) { Text("Contour · outline, tabs").bold(); Callout(1); Spacer(); Text("6 min").foregroundStyle(.secondary) }
-    Text("Contour: cuts around a shape to free it from the blank").foregroundStyle(.secondary).id("E1")
+    HStack(alignment: .top, spacing: 6) {
+      VStack(alignment: .leading, spacing: 6) {
+        Text("Pocket").bold()
+        FormLayout {
+          FormRow("Cut") { ComboBox(items: ["Pocket"], currentText: "Pocket") }
+          FormRow("Name") { LineEdit("Pocket") }
+        }
+        Text("Clears a closed shape down to a flat floor").foregroundStyle(.secondary)
+      }
+      .frame(maxWidth: .infinity).id("E1")
+      Callout(1)
+    }
     HStack(alignment: .top, spacing: 6) {
       FormLayout {
-        FormRow("Shape:") { LineEdit("Side panel L") }
-        FormRow("Side:") { ComboBox(items: ["Outside", "Inside"], currentText: "Outside") }
-        FormRow("Depth:") { HStack { Text("23/32 in").foregroundStyle(.purple); Spacer() }.padding(.horizontal, 5).frame(width: 195, height: 24).background(.surface).border(.purple).cornerRadius(2) }
+        FormRow("Narrowest place") { LineEdit("3/4") }
+        FormRow("Inside corner") { LineEdit("") }
+        FormRow("Depth") { LineEdit("3/8") }
       }
@@ -20,5 +30,9 @@
     HStack(alignment: .top, spacing: 6) {
+      FormLayout { FormRow("Material") { ComboBox(items: ["Softwood"], currentText: "Softwood") } }.frame(maxWidth: .infinity).id("E9")
+      Callout(9)
+    }
+    HStack(alignment: .top, spacing: 6) {
       VStack(alignment: .leading, spacing: 6) {
-        BitCard(picture: "SCR-CAM-06/bit-flat.svg", name: "1/4 in flat upcut", note: "drawer B3")
-        HStack(spacing: 6) { PushButton("Use this tool", default: true); PushButton("Choose another") }
+        BitCard(picture: "SCR-CAM-06/bit-flat.svg", name: "1/4 in flat upcut", note: "B3 · 1/4 in flat upcut")
+        PushButton("Use this tool"); PushButton("Choose another")
       }
@@ -27,27 +41,20 @@
     }
-    HStack(spacing: 6) { Text("Cuts 3/4 in plywood, and clears chips upwards").frame(maxWidth: .infinity, alignment: .leading).id("E4"); Callout(4) }
+    HStack(alignment: .top, spacing: 6) { Text("It is the largest bit that fits the narrowest place, 3/4 in wide, and it reaches the depth of 3/8 in; upcut flutes lift the chips out.").frame(maxWidth: .infinity, alignment: .leading).id("E4"); Callout(4) }
     HStack(alignment: .top, spacing: 6) {
-      VStack { Feeds(feed: "60 in/min", plunge: "20 in/min", chip: "0.0017 in", capped: true) }.frame(maxWidth: .infinity).id("E5").ref("F-CAM-3.AC4")
+      VStack(alignment: .leading, spacing: 6) {
+        HStack(spacing: 10) { RadioButton("Gentle"); RadioButton("Normal", checked: true); RadioButton("Fast") }
+        FormLayout {
+          FormRow("Spindle speed") { LineEdit("21000 rpm") }
+          FormRow("Feed") { LineEdit("75.0 in/min") }
+          FormRow("Plunge feed") { LineEdit("22.5 in/min") }
+          FormRow("Depth per pass") { LineEdit("1/4") }
+          FormRow("") { Text("2 passes").foregroundStyle(.secondary) }
+          FormRow("Chip load") { Text("0.0012 in") }
+        }
+        Text("Nobody has cut with these numbers here yet. They come from the makers of the bits, and the limits from the published data of the machine, not from measuring yours. Start with Gentle on a piece of scrap.").font(.caption).foregroundStyle(.secondary)
+      }
+      .frame(maxWidth: .infinity).id("E5").ref("F-CAM-3.AC4")
       Callout(5)
     }
-    HStack(alignment: .top, spacing: 6) {
-      VStack(alignment: .leading, spacing: 6) {
-        CheckBox("Tabs", checked: true)
-        FormLayout {
-          FormRow("Number:") { SpinBox(value: 6) }
-          FormRow("Width:") { LineEdit("1/2 in") }
-          FormRow("Height:") { LineEdit("1/8 in") }
-        }
-      }
-      .frame(maxWidth: .infinity).id("E7")
-      Callout(7)
-    }
-    HStack(alignment: .top, spacing: 6) {
-      VStack(alignment: .leading, spacing: 6) {
-        AmberLine(text: "The bit does not fit in 1 corner")
-        PushButton("Use a smaller bit")
-      }
-      .frame(maxWidth: .infinity, alignment: .leading).id("E8").ref("F-CAM-2.AC6")
-      Callout(8)
-    }
+    HStack(spacing: 6) { Spacer(); HStack(spacing: 6) { PushButton("Cancel"); PushButton("Add cut", default: true) }.id("E10"); Callout(10) }
   }
@@ -57,6 +64,7 @@
     VStack(alignment: .leading, spacing: 10) {
-      Text("Countersink · screws").bold()
+      Text("Countersink").bold()
       FormLayout {
-        FormRow("Depth:") { LineEdit("3/16 in") }
-        FormRow("") { Link("Reset to model", destination: "#") }
+        FormRow("Hole") { LineEdit("3/16") }
+        FormRow("Screw head") { LineEdit("3/8") }
+        FormRow("Angle") { LineEdit("82") }
       }
@@ -64,8 +72,33 @@
         VStack(alignment: .leading, spacing: 8) {
-          AmberLine(text: "No 82° countersink in the space library. A 90° V-bit leaves the screw head about 0.01 in proud.")
-          HStack(spacing: 8) { PushButton("Use 90° V-bit", default: true); Text("Safe choice").bold().foregroundStyle(.green) }
+          Text("No 82° countersink at least 0.385 in wide in the space library.").foregroundStyle(.orange)
+          Text("A 90° V-bit leaves the screw head about 0.01 in proud.")
+          PushButton("Use 90° V-bit · Safe choice")
           PushButton("Add bit")
         }
-        .padding(8).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.orange).cornerRadius(3).id("E6").ref("F-CAM-3.AC3")
+        .frame(maxWidth: .infinity, alignment: .leading).id("E6").ref("F-CAM-3.AC3")
         Callout(6)
+      }
+    }
+    .padding(8).frame(width: 290).border(.separator)
+    StateCaption(text: "With the toolpaths (#92):")
+    VStack(alignment: .leading, spacing: 10) {
+      HStack(alignment: .top, spacing: 6) {
+        VStack(alignment: .leading, spacing: 6) {
+          CheckBox("Tabs", checked: true)
+          FormLayout {
+            FormRow("Number:") { SpinBox(value: 6) }
+            FormRow("Width:") { LineEdit("1/2 in") }
+            FormRow("Height:") { LineEdit("1/8 in") }
+          }
+        }
+        .frame(maxWidth: .infinity).id("E7")
+        Callout(7)
+      }
+      HStack(alignment: .top, spacing: 6) {
+        VStack(alignment: .leading, spacing: 6) {
+          AmberLine(text: "The bit does not fit in 1 corner")
+          PushButton("Use a smaller bit")
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).id("E8").ref("F-CAM-2.AC6")
+        Callout(8)
       }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 One operation at a time, with the recommended bit, its reason and its numbers together.
+
+**As built (#91).** A cut is planned before the app can make a toolpath: a member chooses the kind of cut, types what the bit has to do and gets a bit with a reason, or is told what a different bit changes. The numbers stand below the presets all the time, because a bit breaks through a number that nobody looked at. They come from the makers' published data; the app says so, and that nobody has cut with them here and nobody has measured the machine. What the shapes of the model give later (E2), the tabs, the check whether the bit reaches every corner and the drawn path come with #92 and #93.
```
