---
id: SCR-SKETCH-02.CR-8
target: SCR-SKETCH-02
kind: correction
version: pending
date: 2026-12-25
issue: "#338"
summary: "as built (#338): the line that names a rule uses the words of the list, an angle outside 0° to less than 360° is refused, Enter holds the angle that is shown"
pins: [definition@0.11.2]
from: ffe830a60b67
to: a8f224f1e365
---

## Clauses

@ meta.serves
- [F-SKT-3, F-APP-6 (E7 I3), F-SKT-2 (E8 S5 S6 I4), F-SKT-10 (E9 S7 I5 I6)]
+ [F-SKT-3, F-APP-6 (E7 I3), F-SKT-2 (E8 S5 S6 S8 S9 I4 I7), F-SKT-10 (E9 S7 I5 I6)]
@ S8 edit
~ state angle held: a rule such as [-"Bottom-]{+"Line+} [-edge-]{+1+} is horizontal" already sets which way the polygon points → Angle shows the angle in grey and takes no typing, Turn is grey, and a line under them names the [-rule:-]{+rule in the words of its row in E3:+} "Held by: [-Bottom-]{+Line+} [-edge-]{+1+} is horizontal"; removing that rule makes both [-available-]{+available; a corner that only lies on a locked point leaves both available, and an angle that would take it off the point is refused (S9)+}
@ S9 insert after S8
+ state angle refused: an angle outside 0° to less than 360°, or one the other rules do not allow → the reason under Angle, such as "The polygon can't turn to 20° around its centre", with the rule in the way; the polygon does not change
@ I7 edit
~ in E8, Enter or leaving Angle turns the polygon at once about its centre to the angle typed, keeping its centre, width and sides, as one undo step, and the angle is then a size that holds it, listed among its rules;{+ Enter on the angle shown holds it there, leaving the field unchanged does not;+} Turn turns it by half the angle between two corners, 30° for a hexagon, which changes a corner at the top into a flat side; Turn polygon… in the right-click menu of a polygon's side selects the polygon and puts the cursor in Angle

## Files

(none)
