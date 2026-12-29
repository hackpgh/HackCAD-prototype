---
id: DLG-ASM-01.CR-2
target: DLG-ASM-01
kind: revision
version: pending
date: 2026-12-28
issue: "#103"
summary: "as built (#103): the picks of a joint are buttons, two check boxes say how the parts meet, limits for every free movement, the marks of the Joints list, Stays still for a placed part, and what Make it move places"
pins: [definition@0.12.3]
from: 495461820182
to: 9c1088d3d025
---

## Clauses

@ E1 edit
~ Type | - | Fixed, Slider, Revolute, Cylindrical, Planar and Ball, each with a small [-moving -]picture and one line, such as [-"Slider:-]{+"Slider"+} [-moves-]{+with "moves+} along one line, like a drawer"
@ E2 edit
~ Moving part | [-pick-]{+button+} | [-Filled-]{+What was picked, such as "Carriage · straight edge", or "Click it in the view"; a click on it picks anew; filled+} in already when opened from Make it move
@ E3 edit
~ Moves on | [-pick-]{+button+} | The part that stays still, with the [-axis-]{+edge+} or face that was [-found-]{+found, or "Nothing yet"+}
@ E4 edit
~ Limits | number fields | Lowest and highest, in length or degrees; =travel is accepted, as are values of the part such as slide.travel; [-No-]{+empty+} [-limit-]{+says "No limit"; a type with several free movements has the two fields+} for [-revolute-]{+each: Travel, Along, Across, Tilt sideways, Tilt forward, Turn+}
@ E5 edit
~ Same as first | several selected parts | Copies type and limits to the other selected [-parts-]{+parts, which "Also chosen" names+}
@ E6 edit
~ Contradiction card | solver | "This slider and Fixed: Carriage [-to-]{+on+} Rail contradict each [-other",-]{+other, so nothing was moved.",+} with Remove this joint and Change Fixed
@ E7 insert after E6
+ How they meet | check boxes | "Bring them together" moves the part so that both picks lie together, on by itself when both are edges, both flat faces or both corners; "Other way round" turns the part to the opposite side

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -7,3 +7,3 @@
   Titled(title: "camera slider") {
-    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Carriage", hint: "Enter adds the joint. Escape removes the preview") tools: {
+    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Carriage", hint: "Enter adds the joint · Esc removes the preview") tools: {
       AssemblyTools(on: "Joint")
@@ -19,7 +19,7 @@
       .frame(maxHeight: .infinity)
-      Label("Joints")
+      Label("Joints of the assembly")
       VStack(alignment: .leading, spacing: 2) {
-        JointRow(mark: "fixed", name: "End plate to Rail", detail: "Fixed", auto: true)
-        JointRow(mark: "fixed", name: "NEMA 17 to End plate", detail: "Fixed")
-        JointRow(mark: "revolute", name: "V-wheel kit to Carriage", detail: "Revolute · No limit")
+        JointRow(mark: "fixed", name: "End plate on Rail", detail: "Fixed", auto: true)
+        JointRow(mark: "fixed", name: "NEMA 17 on End plate", detail: "Fixed")
+        JointRow(mark: "revolute", name: "V-wheel kit on Carriage", detail: "Revolute · No limit")
       }
@@ -40,4 +40,8 @@
         .padding(3).background(.surface).border(.separator).id("E1")
-        HStack(spacing: 6) { Label("Moving part").frame(width: 74); LineEdit("Carriage").frame(maxWidth: .infinity).id("E2"); Callout(2) }
-        HStack(spacing: 6) { Label("Moves on").frame(width: 74); LineEdit("Rail · top edge").frame(maxWidth: .infinity).id("E3"); Callout(3) }
+        HStack(spacing: 6) { Label("Moving part").frame(width: 74); PushButton("Carriage · straight edge").frame(maxWidth: .infinity).id("E2"); Callout(2) }
+        HStack(spacing: 6) { Label("Moves on").frame(width: 74); PushButton("Rail · straight edge").frame(maxWidth: .infinity).id("E3"); Callout(3) }
+        HStack(spacing: 6) {
+          VStack(alignment: .leading, spacing: 4) { CheckBox("Bring them together", checked: true); CheckBox("Other way round") }.id("E7")
+          Callout(7)
+        }
         HStack(spacing: 8) { Text("Limits"); Callout(4) }
@@ -54,3 +58,3 @@
     } history: {
-      Step(label: "Rail"); Step(label: "End plates"); Step(label: "Carriage"); Step(label: "V-wheels"); Step(label: "Slider · preview", state: "active"); RollbackBar()
+      Step(label: "Rail"); Step(label: "End plates"); Step(label: "Carriage"); Step(label: "V-wheels"); RollbackBar()
     }
@@ -58,5 +62,6 @@
   HStack(alignment: .top, spacing: 16) {
-    OtherState(when: "Several parts selected: the second and third drawer", width: 380) {
-      HStack(spacing: 8) { Label("Moving part").frame(width: 74); LineEdit("Drawer 2, Drawer 3").frame(maxWidth: .infinity) }
+    OtherState(when: "Several parts selected: three drawers", width: 380) {
+      HStack(spacing: 8) { Label("Moving part").frame(width: 74); PushButton("Drawer 1 · straight edge").frame(maxWidth: .infinity) }
       HStack(spacing: 8) { Label("Highest").frame(width: 74); LineEdit("=slide.travel").frame(maxWidth: .infinity); Text("22 in").foregroundStyle(.secondary) }
+      Text("Also chosen: Drawer 2, Drawer 3").foregroundStyle(.secondary)
       HStack(spacing: 8) { PushButton("Same as first").id("E5"); Callout(5); Spacer() }
@@ -66,3 +71,3 @@
       VStack(alignment: .leading, spacing: 8) {
-        HStack(spacing: 8) { Text("⚠").font(.title3).foregroundStyle(.red); Text("This slider and Fixed: Carriage to Rail contradict each other").bold() }
+        HStack(spacing: 8) { Text("⚠").font(.title3).foregroundStyle(.red); Text("This slider and Fixed: Carriage on Rail contradict each other, so nothing was moved.").bold() }
         HStack(spacing: 8) { PushButton("Remove this joint"); PushButton("Change Fixed") }
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-Says how one part may move against another, in everyday words.
+Says how one part may move against another, in everyday words. A whole part can be one of the two picks; a fixed joint takes two. The joint is then in the Joints list of the workspace; it is no step of History, which has the steps that shape the parts.
```
