---
id: DLG-SKETCH-06.CR-1
target: DLG-SKETCH-06
kind: correction
version: 0.16.3
date: 2026-12-21
issue: "#300"
summary: "as built (#300): the origin dialog is a small window that closes on a click elsewhere, a formula is worked out once, the letter O stands at the lower right of the mark, Dimension takes the mark as a point, and rules keep the origin of their making in from"
pins: [definition@0.11.0]
from: b6e3aeaf5777
to: c5f47fbca9d7
---

## Clauses

@ E1 edit
~ X field | the origin's x in the sketch's own axes, in the project's units | {+the letter of the axis stands left of it, the same as at the end of the bottom ruler (SCR-SKETCH-01.E17); +}a number, a parameter or a formula as SCR-PARAM-02 takes [-it;-]{+it, with what a formula comes to below the field;+} shows the plane's 0,0 as 0 until an origin is set
@ E2 edit
~ Y field | the origin's y in the sketch's own axes, in the project's units | {+below E1 and +}as E1;{+ its letter is that at the top of the left ruler, so Z+} on the Front [-plane its label reads Z,-]{+plane,+} and{+ Y and Z+} on the Right {+plane, and x and y on a face or a +}plane{+ beside+} the [-labels-]{+project's+} [-read Y and Z, as the rulers' axis names (SCR-SKETCH-01.E17)-]{+origin+}
@ E3 edit
~ Reset button | fixed label |{+ at the left;+} puts the origin back at the plane's 0,0 and closes the [-dialog-]{+dialog; disabled while no origin is set+}
@ E4 edit
~ Done button | fixed label |{+ at the right, the default button;+} keeps the origin as typed and closes the dialog
@ S1 edit
~ state refused: a field holds something that is not a number, a parameter or a formula → the field is red with its reason under it, {+the focus goes back to it, +}and the origin stays as it [-was-]{+was; a name that the project does not have is asked about and made, as SCR-PARAM-02 does, in the same undo step+}
@ I1 edit
~ entry: Set origin… in the right-click menu of the origin mark, a point or an empty place of the sketch [-(SCR-SKETCH-01.I21),-]{+(SCR-SKETCH-01.I21);+} [-opened-]{+a small window with a title bar, at least 300 px wide,+} beside the point clicked [-inside-]{+and wholly on+} the [-view,-]{+screen,+} with the fields holding the origin in [-force-]{+force; it grows when a result or a reason appears below a field+}
@ I2 edit
~ Enter or Done sets the origin as one undo step and moves no shape; the rulers count from it at once; [-Esc-]{+a formula is worked out once, so the origin does not follow its parameters later; Esc, a click elsewhere,+} or a [-click-]{+change of the origin or the sketch from+} elsewhere{+ closes the dialog and+} changes nothing

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -28,4 +28,5 @@
       Text("Counts from the plane's 0,0 until you set one").font(.caption)
-      HStack(spacing: 8) { Label("X"); LineEdit("40").frame(width: 90).id("E1"); Label("Y"); LineEdit("25").frame(width: 90).id("E2"); Callout(1) }
-      HStack(spacing: 8) { PushButton("Reset").id("E3"); PushButton("Done").id("E4"); Spacer() }
+      HStack(spacing: 8) { Label("X"); LineEdit("40").frame(width: 230).id("E1"); Callout(1) }
+      HStack(spacing: 8) { Label("Y"); LineEdit("25").frame(width: 230).id("E2") }
+      HStack(spacing: 8) { PushButton("Reset").id("E3"); Spacer(); PushButton("Done").id("E4") }
     }
```
