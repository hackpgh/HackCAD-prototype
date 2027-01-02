---
id: R-ELEC-029.CR-2
target: R-ELEC-029
kind: revision
version: pending
date: 2027-01-01
issue: 124
summary: "As built (#124): a display is centred on its opening by its picture"
from: c130f7582c63
to: 424e54a9c080
---

## Clauses

@ C3 edit
~ A-ASM-1 MUST position the selected part from a picked opening of the case: with the middle of its [-outline-]{+outline, or of its picture when it is a display whose picture is known,+} on the middle of a window, and with its own centre on the axis of a round hole, as a relation to the opening that is kept with the placement of the part.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -7,3 +7,3 @@
 GoogleTest.
-Given a case with a 110 × 66 mm window and a display on a board (a module stands in for it: the library has no display yet, #124), when the display is placed from the window, then the centres agree to within 0.001 mm and the direction is Case → Part.
+Given a case with a 110 × 66 mm window and a display on a board whose picture is not in its middle, when the display is placed from the window, then the centres of picture and window agree to within 0.001 mm and the direction is Case → Part.
 When the window is moved by 5 mm, then the display has moved by 5 mm.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Place from case positions a part from the case. The member selects the display and clicks the screen window, and the display is centred on it. A button is put concentric with its round opening. The relation is kept: when the window moves, the display moves too, and it cannot be dragged away until the member lets go of the case. A display is centred by its outline; HackCAD does not know where the picture on it is (#124). When the opening is gone, the part stays where it was and HackCAD says so.
+Place from case positions a part from the case. The member selects the display and clicks the screen window, and its picture is centred on it. A button is put concentric with its round opening. The relation is kept: when the window moves, the display moves too, and it cannot be dragged away until the member lets go of the case. A display is centred by its picture, which is often not the middle of the glass; any other part, and a display that was drawn, by its outline. When the opening is gone, the part stays where it was and HackCAD says so.
 
```
