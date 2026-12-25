---
id: SCR-DRAW-01.CR-4
target: SCR-DRAW-01
kind: revision
version: pending
date: 2026-12-25
issue: "#69"
summary: "as built (#69): where the section view starts and which way its offset goes, picking a face, what the chip and Done do; how Section and Detail are placed on a sheet, which way a section looks, what is refused, what goes with a removed view, and the two answers to the hint on hidden depths"
pins: [definition@0.11.2]
from: eff18dcd62b7
to: 444a501bb0f8
---

## Clauses

@ E5 replace
- Suggestion line | hint bar | "This part has hidden depths · Add a section"
+ Suggestion line | hint bar | "This part has hidden depths" with the buttons "Add a section", which starts Section with a line through the largest of them, and "Not on this sheet", after which the sheet does not say it again
@ S5 replace
- state section drawing: after Section → the line across the view follows the mouse with arrows showing the looking direction
+ state section drawing: after Section → the line across the view follows the pointer with its letter and arrows showing the looking direction, and the hint bar says what to click next; after Detail → a circle with its letter follows it; a click that cannot be used is answered there, for example "Click on a view of the part" or "The line does not cross the part"
@ I5 replace
- Section: click two points across a view, then click where the section goes
+ Section: click two points across a view, then click where the section goes; that place decides the looking direction; a point snaps to a corner or to the middle of a round edge and stays with it when the part changes; a line that is almost level or upright becomes so; Esc takes back the last point, then ends the tool; the new view is chosen
@ I8 edit
~ D starts Dimension, and Esc takes back the last pick, then ends it; Delete removes the selected dimension or view, but not the last view of a sheet; {+the sections and details taken from a view go with it; +}Ctrl/Cmd+E exports
@ I9 insert after I8
+ Detail: click the middle of what to show larger, click how far around it to show, then click where the detail goes; the properties change its scale

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -28,3 +28,3 @@
 AppWindow(tab: "Drawing", type: "Machining", units: "mm · 0.01", selected: "Ø22 H7 selected",
-  hint: HStack(spacing: 8) { HStack(spacing: 5) { Text("This part has hidden depths ·"); Link("Add a section", destination: "#") }.id("E5"); Callout(5) }) tools: {
+  hint: HStack(spacing: 8) { HStack(spacing: 5) { Text("This part has hidden depths"); PushButton("Add a section"); PushButton("Not on this sheet") }.id("E5"); Callout(5) }) tools: {
   HBoxLayout(spacing: 4) {
```
