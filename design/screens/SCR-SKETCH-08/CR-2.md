---
id: SCR-SKETCH-08.CR-2
target: SCR-SKETCH-08
kind: correction
version: pending
date: 2026-12-31
issue: "#106"
summary: "As built (#106): Linked is built; a loop is named by the step it comes from; chains in the tree and the history say the words on hover; the interface sketch panel has a field Per side and a swap arrow beside Cuts it"
pins: [definition@0.12.4]
from: 0d62948327ff
to: e25f1c749373
---

## Clauses

@ E1 edit
~ Interface sketch command | on a selected joint's right-click menu {+in the list of joints +}| opens {+a +}sketch[- mode-] on the [-plane-]{+face of the still part+} where the parts [-meet-]{+meet; for a joint that has one, opens that again+}
@ E3 edit
~ Cuts it | the other part | {+a text that +}follows E2; a swap arrow [-between-]{+beside+} [-them-]{+it+} exchanges the two
@ E4 edit
~ Fit | Clearance, Running, Slip or [-Press,-]{+Press | under it the field Per side+} with the number [-shown,-]{+of+} [-or-]{+the+} [-a-]{+fit, which can be+} typed [-clearance-]{+over,+} [-per-]{+the+} [-side-]{+profile+} [-|-]{+that the number comes from, and+} a magnified section {+that +}shows the gap
@ S2 edit
~ state does not fit:{+ a side cannot be built, or+} the cut would break through the part → red ghost with the [-one-line-]{+reason,+} [-reason-]{+such as "The cut goes through Lid, which is only 2 mm thick."; OK is disabled+}
@ I1 replace
- entry: select a joint ▸ Interface sketch
+ entry: right-click a joint ▸ Interface sketch; editing the step in the history of either part opens the same panel
@ I2 edit
~ the panel stays open beside the sketch; Finish sketch applies both sides together{+ as one undo step, as OK does; Cancel takes a new sketch back; leaving for another tab closes the panel and keeps the sketch+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -32,4 +32,3 @@
     HStack(spacing: 6) { Label("Adds it:").frame(width: 56); ComboBox(items: ["Front half", "Back half"], currentText: "Front half").frame(maxWidth: .infinity).id("E2"); Callout(2) }
-    HStack { Spacer(); PushButton("⇅"); Spacer() }
-    HStack(spacing: 6) { Label("Cuts it:").frame(width: 56); ComboBox(items: ["Front half", "Back half"], currentText: "Back half").frame(maxWidth: .infinity).id("E3"); Callout(3) }
+    HStack(spacing: 6) { Label("Cuts it:").frame(width: 56); HStack(spacing: 6) { Label("Back half"); Spacer(); PushButton("⇅") }.frame(maxWidth: .infinity).id("E3"); Callout(3) }
     Divider()
@@ -37,3 +36,4 @@
       VStack(alignment: .leading, spacing: 6) {
-        HStack(spacing: 6) { Label("Fit:").frame(width: 56); ComboBox(items: ["Clearance", "Running", "Slip", "Press"], currentText: "Slip · 0.25 mm").frame(maxWidth: .infinity) }
+        HStack(spacing: 6) { Label("Fit:").frame(width: 56); ComboBox(items: ["Clearance", "Running", "Slip", "Press"], currentText: "Slip").frame(maxWidth: .infinity) }
+        HStack(spacing: 6) { Label("Per side:").frame(width: 56); LineEdit("0.25 mm").frame(maxWidth: .infinity) }
         Image("SCR-SKETCH-08/gap.svg").resizable().frame(width: 222, height: 108)
```
