---
id: DLG-CAM-01.CR-3
target: DLG-CAM-01
kind: revision
version: pending
date: 2026-12-30
issue: "#95"
summary: "as built (#95): the simulation finds what could go wrong before a bit moves, plays the job in the view, estimates its run time and checks the grip; it names what it does not know"
pins: [definition@0.12.4]
from: b734c4dd9848
to: 5cb1d31384f1
---

## Clauses

@ E6 replace
- Workholding | model | Spoilboard and clamps, Vise with soft jaws, or Tape; then "Click the face that sits in the jaws"
+ Workholding | model | Spoilboard and clamps, Vise with soft jaws, or Tape, for the setup that is chosen in the job; none is chosen at the start. With clamps "Add a clamp", a list of them and for the chosen one "From the left", "From the front", "Along X", "Along Y" and "Height"; with a vise "Click the face that sits in the jaws", then "✓ 1 face" and "Pick another face", with "Jaw width" and "Jaw height"
@ E7 edit
~ Grip check | contact result | [-Green-]{+A green+} check{+ with+} "The jaws have enough [-contact",-]{+contact" and the share of their area,+} or an amber reason with [-I-]{+"I+} have checked the [-grip-]{+grip". Tape, no clamp and no choice are never green, because HackCAD cannot check them+}
@ I3 insert after I2
+ A clamp or a jaw is drawn in the view where its numbers put it, and follows them

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(tab: "CAM", type: "Machining", units: "mm · 0.01", selected: "1 face selected", hint: "Click the face that sits in the jaws") tools: {
+AppWindow(tab: "CAM", type: "Machining", units: "mm · 0.01", selected: "1 face selected", hint: "Click a corner of the blank to put the zero there, or drag the zero") tools: {
   CamTools(on: "Job setup")
@@ -53,4 +53,4 @@
       RadioButton("Tape")
-      Text("Click the face that sits in the jaws").foregroundStyle(.secondary)
-      Text("✓ 1 face").bold()
+      HStack(spacing: 6) { Text("✓ 1 face").bold(); PushButton("Pick another face") }
+      HStack(spacing: 6) { Text("Jaw width:"); LineEdit("100 mm").frame(width: 70); Text("Jaw height:"); LineEdit("25 mm").frame(width: 64) }
     }
@@ -58,3 +58,3 @@
     HStack(spacing: 6) {
-      VStack { GreenLine(text: "The jaws have enough contact") }.frame(maxWidth: .infinity).id("E7").ref("F-CAM-4.AC4")
+      VStack { GreenLine(text: "The jaws have enough contact: 82 % of their area.") }.frame(maxWidth: .infinity).id("E7").ref("F-CAM-4.AC4")
       Callout(7)
```
