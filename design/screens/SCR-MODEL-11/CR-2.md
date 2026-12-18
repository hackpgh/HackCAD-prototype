---
id: SCR-MODEL-11.CR-2
target: SCR-MODEL-11
kind: correction
version: 0.12.4
date: 2026-12-18
issue: "#43"
summary: "as built (#43): items are a body; Along path is grey; axis, Fit evenly and the mirror plane as the panel has them; the idler end is in the Insert menu; Mirror's help as card and search line"
pins: [definition@0.7.0]
from: 5466e5856a88
to: 3f3ab86ee2e8
---

## Clauses

@ E1 replace
- Items | picked steps or bodies | "Cell (body)".
+ Items | the picked body | "Cell (body)"; steps are picked through the API only.
@ E2 edit
~ Kind | Linear, Circular, Along path | changes the fields [-below.-]{+below; Along path is grey, "Along path comes in a later version; the API can do it already".+}
@ E4 edit
~ Circular | [-Axis,-]{+Axis (X, Y or Z through the origin, Z by default),+} Count, Angle (360° by default) | equal spacing over the angle.
@ E6 edit
~ Spacing | a value, or Fit evenly | {+with +}Fit evenly [-needs-]{+the+} [-a-]{+field+} [-length:-]{+becomes Over:+} the [-body's-]{+length,+} [-inside-]{+from+} [-or-]{+the+} [-a-]{+origin,+} [-picked-]{+that+} [-edge.-]{+the copies share.+}
@ E8 replace
- Mirror plane | plane, flat face, or a part's Mid-plane | Mirror only.
+ Mirror plane | Right, Front or Top plane with an offset, Mid-plane across X, Y or Z of the body, or A flat face | Mirror only.
@ E11 edit
~ Make this an idler [-end-]{+end…+} | {+item of the Insert +}menu [-item-]{+in the Model workspace,+} on a mirrored copy | asks for the slot [-length,-]{+length in the panel,+} default 10 mm.
@ E12 edit
~ Mirror [-tooltip-]{+help+} | on the tool |{+ the card says "Copy to the other side"; the command search says+} "Makes a matching copy on the other side".
@ S1 edit
~ count 0: no copies and no original;{+ the panel says "0 copies: the original goes too";+} the step stays in the history, marked "0 copies".
@ S2 edit
~ count 1: only the [-original.-]{+original, "1 copy".+}
@ S3 edit
~ copies that miss the body: [-those-]{+the+} [-copies-]{+step+} [-are-]{+is+} amber, "2 copies do not touch the [-part".-]{+part."+}
@ S4 edit
~ bodies that do not touch when merged: "These bodies do not touch, so they stay [-separate".-]{+separate."+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Copies are always equal to the original. Mirror says what it does in its tooltip, because members expected more from it than a mirror image.
+
+One tool serves Pattern, Mirror and Combine: the panel shows the fields of the one that is started. Keep linked switched off is a step of its own in the undo history.
```
