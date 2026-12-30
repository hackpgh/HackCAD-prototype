---
id: R-MOT-001.CR-1
target: R-MOT-001
kind: correction
version: pending
date: 2026-12-30
issue: 108
summary: "as built (#108): sizes from the parts until typed, turns counted past a full turn, a change of the ratio moves nothing, a link without joints goes"
from: 39c279279539
to: f24b8fde9ee9
---

## Clauses

@ C3 edit
~ A-MOT-1 MUST [-take-]{+work out+} the ratio from[- the parts:-] teeth for gears, teeth x pitch for belts, pitch x starts for screws, and pi x module x teeth for [-racks.-]{+racks, with the sizes that the parts state until the member types others.+}
@ C6 edit
~ A-MOT-1 MUST let several{+ lead+} screws be driven together as one movement.
@ C9 edit
~ A-MOT-1 MUST keep a link [-whose joint-]{+that+} has [-been-]{+lost+} [-deleted,-]{+one of its joints,+} marked as incomplete, without moving anything by it.
@ C10 insert after C9
+ A-MOT-1 MUST count the turns of a joint on past a full turn, so that a linked part does not jump at 360 degrees.
@ C11 insert after C10
+ A-MOT-1 MUST leave the parts where they are when the sizes or the direction of a link change.
@ C12 insert after C11
+ A-MOT-1 MUST remove a link of which no joint is left.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Turns and changes
+verifies: [C10, C11, C12]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a gear pair whose pinion states 12 teeth and whose large gear has 36.
+
+**When** the pinion is turned on past a full turn, the part is changed to 18 teeth, and then both joints are deleted.
+
+**Then** the large gear goes on without a jump, nothing moves by the change and the ratio is 2 : 1 from there on, and the link is gone.
--- a/prose.md
+++ b/prose.md
@@ -4,8 +4,10 @@
 - The motion engine must keep the linked movements at their ratio within 0.001 mm or 0.001 degrees in both directions, whichever side is moved.
-- The motion engine must take the ratio from the parts: teeth for gears, teeth x pitch for belts, pitch x starts for screws, and pi x module x teeth for racks.
+- The motion engine must work out the ratio from teeth for gears, teeth x pitch for belts, pitch x starts for screws, and pi x module x teeth for racks, with the sizes that the parts state until the member types others.
 - The motion engine must stop all linked movements when any of them reaches its limit.
 - The motion engine must refuse a link that would drive a joint that another link already drives, or that would close a loop with a different ratio, naming the other link.
-- The motion engine must let several screws be driven together as one movement, and must let a link's direction be reversed.
+- The motion engine must let several lead screws be driven together as one movement, and must let a link's direction be reversed.
 - The motion engine must work out steps per mm and steps per degree from the motor's steps per turn (200 by default), the microstepping (1/16 by default) and the ratio, shown to 2 decimals.
-- The motion engine must keep a link whose joint has been deleted, marked as incomplete, without moving anything by it.
+- The motion engine must keep a link that has lost one of its joints, marked as incomplete, without moving anything by it, and must remove a link of which no joint is left.
+- The motion engine must count the turns of a joint on past a full turn, so that a linked part does not jump at 360 degrees.
+- The motion engine must leave the parts where they are when the sizes or the direction of a link change.
 
```
