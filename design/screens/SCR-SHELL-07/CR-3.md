---
id: SCR-SHELL-07.CR-3
target: SCR-SHELL-07
kind: revision
version: pending
date: 2026-12-25
issue: "#69"
summary: "as built (#69): where the section view starts and which way its offset goes, picking a face, what the chip and Done do; how Section and Detail are placed on a sheet, which way a section looks, what is refused, what goes with a removed view, and the two answers to the hint on hidden depths"
pins: [definition@0.11.2]
from: d821dc9348b0
to: 1122d1823329
---

## Clauses

@ E1 edit
~ "Plane" choices "Front", "Top", "Right", "Pick a face" | origin planes or a flat face | starts on the plane most square to the [-view-]{+view, through the middle of the model; after "Pick a face" the panel asks "Click a flat face of the model", and the plane stays where that face was, also when the model changes+}
@ E2 edit
~ Section plane in the viewport with an arrow | the offset | [-translucent;-]{+a translucent rectangle with a dashed outline, a little larger than the model;+} dragging the arrow moves [-it-]{+it, and its label shows the offset; hidden while the panel is closed+}
@ E3 edit
~ "Offset" field | the plane's distance from its start | follows the drag; accepts typed values and [-units-]{+units; a positive offset goes away from the eye, and into the body from a picked face+}
@ E5 edit
~ "Done" and "Close section" buttons | — | [-Done-]{+"Done"+} keeps the slice and closes the panel; [-Close-]{+"Close+} [-section-]{+section"+} restores the whole view
@ E6 edit
~ "Section on" chip at the top of the viewport | the view state | shown while a slice is active and the panel is closed; a click reopens the [-panel-]{+panel, where "Close section" is+}
@ S1 edit
~ state cutting: → cut faces are filled in the body's colour with diagonal hatching; everything in front of the plane is [-hidden-]{+hidden, and cannot be pointed at or clicked+}
@ S2 edit
~ state plane misses the model: → the panel says "The plane doesn't touch the model" and the model stays [-whole-]{+whole; not while the plane lies in the picked face+}
@ S3 edit
~ state curved face picked: →{+ the panel says+} "Pick a flat face"; the plane does not change
@ I1 edit
~ entry: View ▸ Section, or "Section" in command [-search-]{+search; not available without a body, with the reason "There is no body to cut yet"+}
@ I3 edit
~ Esc closes the panel and removes the [-slice-]{+slice, as "Close section" does; opening a project does too+}
@ I4 insert after I3
+ starting a tool or changing to another workspace closes the panel and keeps the slice, as "Done" does

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-A slice through the view for checking walls, lips and clearances. It is a way of looking, not a feature: nothing joins the history and exports are unaffected. The hatching means colour is not the only cue for cut material. Arrow-key steps are assumed.
+A slice through the view for checking walls, lips and clearances. It is a way of looking, not a feature: nothing joins the history, and exports and the picture of the project are unaffected. The hatching means colour is not the only cue for cut material. Arrow-key steps are assumed. The picture shows the chip E6 together with the panel so that both can be seen; in the app the chip is there only while the panel is closed. Only bodies are cut: sketches, grids and previews of a tool are drawn whole.
```
