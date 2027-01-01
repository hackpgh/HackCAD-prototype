---
id: R-ELEC-030.CR-1
target: R-ELEC-030
kind: correction
version: pending
date: 2027-01-01
issue: "#122"
summary: "as built (#122): the copy opens without a file and is named when it is saved, the description says what nobody has tried, the face styles are two variants, and traces have to be routed again after controls move"
from: 81e666d46000
to: cae9cadf91f4
---

## Clauses

@ C1 edit
~ A-LIB-1 MUST ship a Handheld sample in the start screen's gallery with a controller board, a front and back shell, caps, a display {+drawn to a published 5 inch panel +}and a battery pocket.
@ C2 edit
~ A-LIB-1 MUST ship it with [-every-]{+all+} [-control-]{+11 controls+} placed{+ from their openings in the case+} and pin-mapped, the board routed with 0 errors and 0 unrouted, and 0 collisions in the assembly.
@ C3 edit
~ A-PRM-1 MUST drive the board outline and the case outline from the same parameters for face style [-(Switch-like-]{+(the+} [-or-]{+variants Switch-like and+} Deck-like), screen size and control positions.
@ C4 edit
~ A-UI-1 MUST open the sample as an independent copy [-that-]{+without a file, which+} the member names [-and-]{+when+} [-saves.-]{+saving it.+}
@ C5 insert after C4
+ A-LIB-1 MUST say in the sample's description that nobody has printed or built it and that traces may need routing again after a change.
@ V2 insert after V1
+ After a change that moves controls, the design check names the connections to route again.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -9,2 +9,3 @@
 When the face width is raised by 10 mm, then the board and both shells are 10 mm wider and every feature rebuilds.
-When the face style is changed, then every feature rebuilds.
+When the face style is changed, then every feature rebuilds, the interference check still gives 0 collisions, and the design check lists the connections to route again; changed back, it lists none.
+When the screen is made larger and the controls are moved, then the board follows, every feature rebuilds and there are 0 collisions.
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: Open as a copy
-verifies: [C4]
+verifies: [C4, C5]
 ---
@@ -7,2 +7,2 @@
 Qt Test.
-Given the start screen, when Handheld is clicked in the gallery and the name "my-handheld" is given, then a project with that name opens; after a change is saved, opening the sample again shows it unchanged.
+Given the start screen, when Handheld is clicked in the gallery, then its description says that nobody has printed or built it, and "Start from this" opens a project without a file; saved as "my-handheld" with a change, it has that name, and opening the sample again shows it unchanged.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,6 @@
-**Requirement.** The start screen's gallery has a finished Handheld project: a controller board that is pin-mapped and routed, a front and back shell, caps, a display and a battery pocket. A member opens it as a copy and changes it.
+**Requirement.** The start screen's gallery has a finished Handheld project: a controller board that is pin-mapped and routed, a front and back shell, caps, a display and a battery pocket. A member opens it as a copy, changes it and gives it a name when saving it.
 
-Its parameters are the face style (Switch-like or Deck-like), the screen size and the positions of the controls. The outlines of board and case both follow them, so making the face 10 mm wider makes both 10 mm wider. The sample as shipped has no design errors, nothing unrouted and no collisions. After a change that moves controls, some traces may need routing again, and the design check says so.
+Its parameters are the face style (two variants, Switch-like and Deck-like), the screen size and the positions of the controls. The outlines of board and case both follow them, so making the face 10 mm wider makes both 10 mm wider. The sample as shipped has no design errors, nothing unrouted and no collisions. After a change that moves controls, some traces may need routing again, and the design check says so. The parts on the back of the board stay where they are, so a much smaller screen can make one touch the back shell; the interference check reports that.
+
+The display is a drawn part with the published size of a 5 inch panel, without its driver board and cables. The battery is not wired, because the library has no charger for it. Nobody has printed or built the sample, and its description says so.
 
```
