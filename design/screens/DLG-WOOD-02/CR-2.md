---
id: DLG-WOOD-02.CR-2
target: DLG-WOOD-02
kind: correction
version: pending
date: 2026-12-27
issue: "#79"
summary: "as built (#79): the turning profile and its 1:1 template"
pins: [definition@0.12.3]
from: 1faa95f7cbf3
to: b08d0548fae5
---

## Clauses

@ E3 edit
~ Station table | the profile |{+ number,+} distance from the top and diameter of each [-station-]{+station; "Station", "From the top, in", "Diameter, in"+}
@ S1 edit
~ state reminder: after Print → "In the print window choose Actual size, not Fit to page. Then measure the 1 in square." with "Continue"{+ and "Cancel"; in a project in millimetres "25 mm square"+}
@ S2 insert after S1
+ state too wide: the part does not fit across the paper → "This part is too wide for Letter paper. Choose Tabloid", and Print and Save PDF are off
@ I1 replace
- entry: select the turned part ▸ "Drawing" ▸ "Turning template"
+ entry: select the turned part ▸ "Drawing" ▸ "Turning template", which is in the toolbar while there is a turned part; with one turned part nothing has to be selected

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -19,4 +19,4 @@
       HStack(spacing: 8) { Text("Stations").bold(); Callout(3) }
-      TableWidget(columns: ["Station", "From the top", "Diameter"],
-                  rows: [["Square ends", "5 in", "square"], ["Bead", "6 in", "Ø2"], ["Cove", "7 1/2 in", "Ø1 1/2"], ["Taper top", "8 1/2 in", "Ø1 7/8"], ["Ankle", "17 1/2 in", "Ø1 1/8"]])
+      TableWidget(columns: ["Station", "From the top, in", "Diameter, in"],
+                  rows: [["1", "5 1/2", "Ø2"], ["2", "6 1/2", "Ø1 1/2"], ["3", "7 1/2", "Ø1 7/8"], ["4", "17", "Ø1 1/8"], ["5", "18 1/4", "Ø1 3/8"]])
         .id("E3")
```
