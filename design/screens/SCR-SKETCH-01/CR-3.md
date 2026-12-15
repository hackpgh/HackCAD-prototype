---
id: SCR-SKETCH-01.CR-3
target: SCR-SKETCH-01
kind: revision
version: 0.6.6
date: 2026-12-15
issue: "#15"
summary: "as built (#15): what moving the view, keys, undo, drags and closing do in the middle of a shape; the origin and existing points as snaps; regions found by the sketch solver"
pins: [definition@0.4.0]
from: 389f904d43fb
to: 9503cea95fdc
---

## Clauses

@ E4 edit
~ Value field at the cursor | the sizes of the shape being drawn | typing replaces the [-value;-]{+value, and digits go into the first field that nothing was typed into;+} Tab moves to the next; Enter [-accepts-]{+accepts; the reason a value cannot be is shown below the fields; they stay clear of the buttons over the canvas+}
@ E12 insert after E11
+ From the centre | checkbox in the upper left corner of the canvas, only while Rectangle or Arc is active | the first click is the centre; holding Ctrl does the same
@ S5 edit
~ state crossing: an outline crosses itself → no shading, the crossing is circled, and the hint bar reads "This outline crosses itself here"{+ once no shape is being drawn+}
@ I2 edit
~ exit: Finish sketch, or Enter when no tool or field is active; Esc [-first-]{+undoes+} [-cancels-]{+one thing at a time: the typed value, the unfinished shape,+} the tool,[- then clears-] the selection, and [-with-]{+then+} [-neither-]{+it+} [-active-]{+finishes the sketch; Enter ends a chain of lines, accepts an unfinished shape where the pointer is, or ends the tool, before it+} finishes the sketch
@ I4 edit
~ Line: click point to [-point-]{+point,+} and [-double-click-]{+stop+} [-to-]{+with+} [-stop;-]{+a double-click, Enter, Esc or a click on the first point;+} drag from [-an-]{+the+} [-endpoint-]{+end of a line or arc+} for a tangent arc
@ I10 insert after I9
+ the next point is placed by a click, or where a drag from the last one ends
@ I11 insert after I10
+ panning, orbiting, zooming and scrolling keep the unfinished shape, also in Pan and Orbit mode; another tool drops it and keeps what is finished
@ I12 insert after I11
+ undo in a chain of lines takes back its last line, and the chain goes on from the end that is left

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 With nothing selected, the tool asks instead of refusing: what lies under the pointer lights up, and the hint bar says what to click. While a sketch is open the tools of the Model toolbar are unavailable and say "Finish the sketch first". Choosing another workspace finishes the sketch.
+
+Every region is shaded, also one inside a circle or a slot, which the mockup leaves plain. The crossing's message is shown to everybody, with or without guidance, because it is a fact about the sketch and no instruction.
```
