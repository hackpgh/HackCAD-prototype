---
id: DLG-CAM-06.CR-3
target: DLG-CAM-06
kind: revision
version: pending
date: 2027-01-01
issue: "#101"
summary: One named spot where Z is set, also after a bit change; a height that stands out is confirmed or measured again; points that are cut away are marked; a map that cannot be read stays on; 0.01 mm more depth than the copper; the side and how the blank lies are named where heights are taken (#101)
pins: [definition@0.12.4]
from: 1f294c374069
to: 4cc439517b63
---

## Clauses

@ E3 edit
~ Probe steps | generated file | "Save probe file…", run it, then "Load results…", with a reminder to test the contact by hand first and not to resume a file that stopped because a point was not touched{+ but to raise the bit by hand first; the results are X, Y and Z in each line, in this order+}
@ E4 edit
~ Manual steps | guide | "Move to point ‹n›: X ‹x›, Y ‹y›. Lower the bit until it just touches the copper. Type the Z you read. Raise the bit before you move on." with "Next point"; X and Y are what the machine shows at the {+point. A refused reading stays in the field with its +}point
@ E6 edit
~ Before you measure | fixed text | That the bit of the isolation is used with the spindle off, that X, Y and Z zero are set [-on-]{+first, that+} the [-copper first, and that zeros and -]board [-stay-]{+is+} [-as-]{+not+} [-they are-]{+moved+} until the isolation is [-cut-]{+cut, at which spot alone Z is set, before measuring, after every bit change and before the cut, and what to do when that spot cannot be touched+}
@ E8 insert after E7
+ Confirm | state S6 | "Point ‹n› is right" accepts a height that stands out as it was read; a change of a height near it asks again
@ E9 insert after E8
+ Side | setup | The setup, the side that lies up in it and how the blank was turned, above the manual steps and the probe steps, so that nobody measures or loads the other side
@ S4 edit
~ state hindered: a point lies beside the [-blank or-]{+blank,+} too near to a clamp or a [-pin-]{+pin, or on or next to a place that is cut away before+} → it is named with the reason, and another number of columns or rows is asked for
@ S6 insert after S5
+ state stands out: a height differs by more than 0.3 mm from what the points around it suggest → the point is ringed in the map and named, and there is no G-code until it is confirmed (E8) or measured again

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -6,3 +6,3 @@
 VStack(alignment: .leading, spacing: 16) {
-  Text("Use the bit that will cut the isolation, with the spindle off. Set X, Y and Z zero on the copper first. Then do not change them and do not move the board until the isolation is cut.").id("E6")
+  Text("Use the bit that will cut the isolation, with the spindle off. Set X, Y and Z zero first, and do not move the board until the isolation is cut. The heights of setup Top count from one spot, its Z zero: top, front-left corner, at X0 Y0. Mark it. Set Z only there and always in the same way: before you measure, after every bit change and before the cut.").id("E6")
   HStack(alignment: .top, spacing: 20) {
@@ -22,2 +22,11 @@
       HStack(spacing: 8) { HStack(spacing: 8) { Text("Method"); Text("Touch off by hand").bold(); Text("Readings in"); Text("mm").bold() }.id("E2").ref("F-CAM-6.AC5"); Callout(2) }
+      StateCaption(text: "When a height stands out:")
+      HStack(spacing: 8) {
+        VStack(alignment: .leading, spacing: 6) {
+          Text("Point 8 is 0.5 mm higher than the points around it suggest. Measure it again, or confirm it if it is right.")
+          PushButton("Point 8 is right")
+        }.id("E8")
+        Callout(8)
+      }
+      HStack(spacing: 8) { Text("Setup Top: the side that is up when the job begins.").id("E9"); Callout(9) }
       HStack(alignment: .top, spacing: 8) {
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**As built (#101).** The dialog stays open beside the window, so that the member can go between the machine and the computer. Numbers, colours and places are those of the side that is being cut: after the board is turned over, the other side has a map of its own. Heights are measured from Z zero on the copper, a raised place is above zero. No machine that HackCAD ships with is marked as having a probe, because none of them was tried with one, so the method is Touch off by hand there and the probe steps do not appear.
+**As built (#101).** The dialog stays open beside the window, so that the member can go between the machine and the computer. Numbers, colours and places are those of the side that is being cut: after the board is turned over, the other side has a map of its own. Heights are measured from Z zero on the copper, a raised place is above zero. Z has to be set again after a bit change; this does no harm at the same spot, and at another one it makes every cut too deep or too shallow, so the spot is named. A height that stands out is asked about because −0.05 typed in inches is −1.27 mm. No machine that HackCAD ships with is marked as having a probe, because none of them was tried with one, so the method is Touch off by hand there and the probe steps do not appear.
```
