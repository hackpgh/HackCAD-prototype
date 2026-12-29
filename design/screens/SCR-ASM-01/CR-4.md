---
id: SCR-ASM-01.CR-4
target: SCR-ASM-01
kind: revision
version: pending
date: 2026-12-28
issue: "#103"
summary: "as built (#103): the picks of a joint are buttons, two check boxes say how the parts meet, limits for every free movement, the marks of the Joints list, Stays still for a placed part, and what Make it move places"
pins: [definition@0.12.3]
from: 1a57a6ff64e3
to: 6d044c4e9247
---

## Clauses

@ E1 edit
~ Assembly toolbar | fixed | Insert, New sub-assembly, Open, Dissolve, Export [-assembly;-]{+assembly, Joint;+} later also[- Joint,-] Position, Links, Motion, Explode, Interference, Print BOM
@ E3 edit
~ Joints list | joints and links | [-Type-]{+Under the tree while there are joints, "Joints of the assembly": type+} mark, the two part names and limits; "added automatically" on joints made for touching [-parts-]{+parts, "not needed" on one that others make up for, "cannot be held" on one that does not fit any longer; double-click changes one, Delete takes it away+}
@ E5 edit
~ Joint suggestion | connectors | [-Ghost-]{+A+} [-of-]{+part dropped from+} the [-part-]{+library is shown+} in place with "Enter to accept · Tab for next (1 of [-4)"-]{+4)"; Esc leaves it where it was dropped+}
@ E7 edit
~ Make it move | selected part in Model | Button in the part's menu and properties; {+places the parts that are not placed yet and +}opens this workspace with the Joint panel and the part already picked
@ E9 edit
~ Properties of a placed part | the chosen instance | Name, "Made from", "Position X", "Position Y", "Position Z", "Turn about X", "Turn about Y", "Turn about Z", "Placed as" with Part and Reference, "Show in the [-view"-]{+view", "Stays still"+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -7,3 +7,3 @@
   Titled(title: "cast side plate") {
-    AppWindow(tab: "Assembly", type: "Machining", units: "mm · 0.01", selected: "NEMA 17", hint: "Press Enter to join the motor here, or Tab for the next suggestion") tools: {
+    AppWindow(tab: "Assembly", type: "Machining", units: "mm · 0.01", selected: "NEMA 17", hint: "In the hole · Enter to accept · Tab for next (1 of 4) · Esc leaves it where it was dropped") tools: {
       HStack(spacing: 4) { AssemblyTools(on: "Insert") }.id("E1"); Callout(1)
@@ -24,7 +24,7 @@
       .id("E2").frame(maxHeight: .infinity)
-      HBoxLayout { Callout(3); Label("Joints") }
+      HBoxLayout { Callout(3); Label("Joints of the assembly") }
       VStack(alignment: .leading, spacing: 2) {
         JointRow(mark: "slider", name: "Gantry on Y rail", detail: "Slider · 0 to 300 mm")
-        JointRow(mark: "fixed", name: "Motor bracket to Y rail", detail: "Fixed", auto: true)
-        JointRow(mark: "fixed", name: "NEMA 17 to Motor bracket", detail: "Fixed")
+        JointRow(mark: "fixed", name: "Motor bracket on Y rail", detail: "Fixed", auto: true)
+        JointRow(mark: "fixed", name: "NEMA 17 on Motor bracket", detail: "Fixed")
       }
@@ -57,3 +57,3 @@
     } history: {
-      Step(label: "Y rails"); Step(label: "Gantry"); Step(label: "Slider: Gantry"); Step(label: "NEMA 17 · preview", state: "active"); RollbackBar()
+      Step(label: "Y rails"); Step(label: "Gantry"); Step(label: "NEMA 17 · preview", state: "active"); RollbackBar()
     }
@@ -81,2 +81,3 @@
         CheckBox("Show in the view", checked: true)
+        CheckBox("Stays still")
       }
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-Placing, grouping and moving are built; the joints, positioning, links, motion, exploded view, interference, parts list, filters and Make it move come with their own issues. A part goes to the right of what is there and can then be dragged over the ground, nudged or given a position. A drag out of the tree or the library does not place a part yet: Insert has all parts and sub-assemblies of the project in its list, and Insert in the library places a part here while this workspace is shown. What is chosen always belongs to one sub-assembly, so that it can move and be grouped together.
+Placing, grouping, moving, the joints and Make it move are built; positioning, links, motion, exploded view, interference, parts list and filters come with their own issues. A part goes to the right of what is there and can then be dragged over the ground, nudged or given a position. A drag out of the tree or the library does not place a part yet: Insert has all parts and sub-assemblies of the project in its list, and Insert in the library places a part here while this workspace is shown. A part of the library can be dropped on a placed part: what fits there is shown, and Enter joins the two. What is chosen always belongs to one sub-assembly, so that it can move and be grouped together.
```
