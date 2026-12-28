---
id: DLG-LIB-03.CR-2
target: DLG-LIB-03
kind: correction
version: pending
date: 2026-12-28
issue: "#83"
summary: "as built (#83): router bases shelf with screws and holes on the cards, Measure from my plate with holes on a bolt circle or by place, and the Pattern list of the Hole tool"
pins: [definition@0.12.3]
from: eed376560de1
to: e9934bb17f33
---

## Clauses

@ E1 edit
~ Shape | Round or Rectangular | [-picture-]{+changes+} [-with-]{+which+} [-numbered-]{+sizes+} [-places-]{+are+} [-to-]{+asked+} [-measure.-]{+for and the picture.+}
@ E2 edit
~ Size | diameter, or width, height and corner radius | [-—-]{+square corners have the radius 0.+}
@ E3 replace
- Thickness | value | —
+ Thickness | value | every measure takes a length in any unit, or a sum of lengths.
@ E4 edit
~ Holes | [-number,-]{+number+} [-bolt-circle-]{+from 1 to 12, hole size, and either "On a bolt circle" with its+} diameter or {+"By +}X and [-Y-]{+Y" with both for each hole, measured from the middle+} of [-each,-]{+the+} [-hole size-]{+plate+} | "Measure from edge to edge of opposite holes" helps with the bolt circle.
@ E6 edit
~ Name | field | "My router [-plate".-]{+plate", or the next free name after it ("My router plate 2").+}
@ E7 edit
~ Live picture | plate drawn to scale{+ with the numbers of the measures+} | the place to measure next is [-highlighted.-]{+highlighted; before there is a size it shows an example plate.+}
@ S1 replace
- incomplete: Save is off and the missing measure is named.
+ incomplete: Save is off and a line under the form names the first missing measure and how to take it, "Next: 3 Hole size · …".
@ S2 edit
~ holes outside the plate: the holes are [-red,-]{+red in the picture,+} "This hole is outside the [-plate".-]{+plate", and Save is off.+}
@ S3 insert after S2
+ name taken: "The library already has a part with this name · Choose another one", and Save is off.
@ I3 edit
~ "Edge to edge" accepts the outer distance of two opposite holes and works out the bolt [-circle.-]{+circle, which is shown under it; it is off for an odd number of holes, which has no opposite ones.+}
@ I4 insert after I3
+ Save puts the plate into My library with the source "Measured by me" and the date, closes the dialog and shows the part on its shelf; Cancel saves nothing.
@ A1 edit
~ every measure has a text [-description.-]{+description, and so has the picture.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -14,5 +14,7 @@
         HStack(spacing: 8) { Label("3  Hole size:").frame(width: 120); LineEdit("3/16 in").frame(width: 130) }
-        HStack(spacing: 8) { Label("4  Bolt circle:").frame(width: 120); LineEdit("5 1/2 in").state(.focused).frame(width: 130) }
-        HStack(spacing: 8) { Label("").frame(width: 120); CheckBox("Edge to edge") }
+        HStack(spacing: 8) { Label("").frame(width: 120); HStack(spacing: 12) { RadioButton("On a bolt circle", checked: true); RadioButton("By X and Y") } }
+        HStack(spacing: 8) { Label("4  Bolt circle:").frame(width: 120); LineEdit("5 11/16 in").state(.focused).frame(width: 130) }
+        HStack(spacing: 8) { Label("").frame(width: 120); CheckBox("Edge to edge", checked: true) }
         Text("Measure from edge to edge of opposite holes").font(.caption).foregroundStyle(.secondary)
+        Text("Bolt circle: 5 1/2 in").font(.caption).foregroundStyle(.secondary)
       }
@@ -25,3 +27,4 @@
   }
-  HStack(spacing: 8) { Spacer(); PushButton("Save", default: true) }
+  Text("Everything is measured · Save puts the plate into My library")
+  HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Save", default: true) }
 }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
-A short guided form: which shape, which sizes, where the holes are. The result goes to My library as a normal part.
+A short guided form: which shape, which sizes, where the holes are. The result goes to My library as a normal part, whose footprint cuts its screw holes and its opening.
+
+The middle of a hole cannot be touched with calipers, so the member may measure from outer edge to outer edge of two opposite holes; the program takes off one hole and shows the bolt circle it worked out.
```
