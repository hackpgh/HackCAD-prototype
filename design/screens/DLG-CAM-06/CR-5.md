---
id: DLG-CAM-06.CR-5
target: DLG-CAM-06
kind: revision
version: pending
date: 2027-01-01
issue: "#101"
summary: Heights far from the zero and heights in another unit than the machine's are asked about once for the whole map, and an answer given twice is called so (#101)
pins: [definition@0.12.4]
from: f5920808ab74
to: 76be32d1453e
---

## Clauses

@ E8 edit
~ Confirm | states [-S6-]{+S6, S7+} and [-S7-]{+S8+} | "Point ‹n› is right" accepts a height that stands out as it was read, and "These heights are right" heights that do not fit the [-zero;-]{+zero or are far from it, and "They were read in inches" or "They were read in mm" the unit;+} any change of a height asks again
@ S7 edit
~ state does not fit the zero: the heights at the zero of the job, or nearest to it, are too far from {+0, or all points are known and one is more than 0.6 mm from +}0 → the height is named with what was typed and its unit,{+ in one question for all heights,+} and there is no G-code until the heights are confirmed (E8) or measured again
@ S8 insert after S7
+ state another unit: all points are known and some were entered in another unit than the one of the machine → before any other question it is asked whether they were really read in it, with one height in both units, and there is no G-code until that is confirmed (E8) or they are entered again

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -30,4 +30,7 @@
       }
-      StateCaption(text: "When the heights do not fit the zero:")
+      StateCaption(text: "When the heights do not fit the zero, or are far from it:")
       PushButton("These heights are right")
+      StateCaption(text: "When they were entered in another unit than the one of the machine:")
+      Text("All 15 heights were entered in inches, but the machine works in mm. Point 5, for example: -0.05 in is -1.27 mm. Were they really read in inches? If not, enter them again in mm. If they were, confirm it.")
+      PushButton("They were read in inches")
       HStack(spacing: 8) { Text("Setup Top: the side that is up when the job begins.").id("E9"); Callout(9) }
```
