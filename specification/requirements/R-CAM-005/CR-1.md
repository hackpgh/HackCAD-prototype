---
id: R-CAM-005.CR-1
target: R-CAM-005
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are"
from: 073e3a4dc297
to: f773a469e2e3
---

## Clauses

@ C1 edit
~ A-PROF-1 MUST hold for each tool: type (flat, ball, bull nose, V-bit, tapered ball, drill, countersink, surfacing, tap), flute style (upcut, downcut, compression, straight), diameter, tip angle or corner radius where the type has one, cutting length, reach below the holder, shank diameter, flutes, chip [-load-]{+load, depth per pass and spindle speed+} per material, shop [-name-]{+name, drawer,+} and [-drawer.-]{+whether the bit is there.+}
@ C8 insert after C7
+ A-PROF-1 MUST bring a starter set of bits from the published data of their makers, each with the source and the day it was read for its sizes and for its speeds, and MUST NOT show any of them as a bit that the space has.
@ C9 insert after C8
+ A-PROF-1 MUST let a member save, change and remove a bit in the space's library or in the member's own, a bit of the member coming before one of the space and that before the starter set, and a bit of the starter set that is saved keeping its ID.
@ C10 insert after C9
+ A-PROF-1 MUST leave out, not fill in, a chip load, a depth per pass or a spindle speed that no source gives, and MUST say so where it is asked for.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: The starter set is not an inventory
+verifies: [C8, C10]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** the built-in bits and no library of the space.
+
+**When** the library is read.
+
+**Then** every bit names the source, the link and the day for its sizes and for its speeds, no depth per pass is deeper than the bit is wide, a number that no source gives is absent, and no bit counts as owned.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: A bit is saved in a library and removed again
+verifies: [C5, C9]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a bit of the starter set, a folder of the space and a folder of a member.
+
+**When** the bit is saved with a drawer in the space library, then in the library of the member, and both are removed again.
+
+**Then** it keeps its ID and is owned, the bit of the member comes before that of the space, and at the end the bit of the starter set is back and not owned.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- The profile store must hold for each tool: type (flat, ball, bull nose, V-bit, tapered ball, drill, countersink, surfacing, tap), flute style (upcut, downcut, compression, straight), diameter, tip angle or corner radius where the type has one, cutting length, reach below the holder, shank diameter, flutes, chip load per material, shop name and drawer.
+- The profile store must hold for each tool: type (flat, ball, bull nose, V-bit, tapered ball, drill, countersink, surfacing, tap), flute style (upcut, downcut, compression, straight), diameter, tip angle or corner radius where the type has one, cutting length, reach below the holder, shank diameter, flutes, chip load, depth per pass and spindle speed per material, shop name, drawer, and whether the bit is there.
 - The profile store must refuse a tool with a diameter, a cutting length or a flute count that is not greater than zero, a cutting length greater than the reach, or an included angle outside 10 to 170 degrees, naming the field.
@@ -6,5 +6,8 @@
 - The profile store must mark each tool as owned by the space or not, and must keep working from the last copy when the space library's folder cannot be reached.
+- The profile store must bring a starter set of bits from the published data of their makers, each with the source and the day it was read for its sizes and for its speeds, and must not show any of them as a bit that the space has.
+- The profile store must let a member save, change and remove a bit in the space's library or in the member's own, a bit of the member coming before one of the space and that before the starter set, and a bit of the starter set that is saved keeping its ID.
+- The profile store must leave out, not fill in, a chip load, a depth per pass or a spindle speed that no source gives, and must say so where it is asked for.
 - The app window must show owned tools first with their shop name and drawer, filtered by type and size.
 
-**Rationale.** The collision checks are only as good as the bit's reach and cutting length, so impossible values must be refused at the source. Shop names let a member match the bit in the drawer (SRC-15#p55).
+**Rationale.** The collision checks are only as good as the bit's reach and cutting length, so impossible values must be refused at the source. Shop names let a member match the bit in the drawer (SRC-15#p55). Nobody has listed the bits of the space yet, so the starter set (#91) is only something to pick from: a bit counts as owned when a member adds it after looking in the drawer.
 
```
