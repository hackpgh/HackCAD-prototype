---
id: R-ELEC-026.CR-1
target: R-ELEC-026
kind: correction
version: pending
date: 2027-01-01
issue: "#122"
summary: "As built (#122): which boards can go into a case, corner supports that only carry, wider corners with screws, a fan too large is refused, and what is not checked is said"
from: 42305364a7e5
to: aefcce615859
---

## Clauses

@ C1 edit
~ A-EVAL-1 MUST build from [-any-]{+a board drawn in the project, a module, a reference+} board or{+ a+} mounting plate one Enclosure feature with two closed bodies, [-a-]{+"Enclosure+} [-base-]{+base"+} and [-a-]{+"Enclosure+} [-lid,-]{+lid",+} both with the process [-print.-]{+print; the lid is a step of its own in the history of its part and opens the same settings.+}
@ C5 edit
~ A-EVAL-1 MUST stand a standoff under each mounting hole for the chosen fixing, or four corner [-supports-]{+supports, which carry the board and do not hold it down,+} when the board has no holes.
@ C6 edit
~ A-EVAL-1 MUST close the lid with a snap fit or with screws at the corners, using the clearance of the project's printer [-profile.-]{+profile; corner screws MUST stand in posts that make the case wider at its corners.+}
@ C7 edit
~ A-EVAL-1 MUST add for a fan of 30 or 40 mm a round grille and four screw holes 24 or 32 mm apart in the [-lid.-]{+lid, and refuse a fan for which the lid is too small.+}
@ C10 edit
~ A-UI-1 MUST show both bodies as a preview with the lid lifted, with all values filled in before anything is [-typed.-]{+typed, and say what the case is made from and what it does not check.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,7 +1,7 @@
-**Requirement.** Enclosure builds a printable case around a board: a base with standoffs and a lid. It works for drawn, linked, proto and reference boards and for mounting plates.
+**Requirement.** Enclosure builds a printable case around a board: a base with standoffs and a lid. It works for boards drawn in the project, modules from the library, reference boards and mounting plates. A linked board (#117) can use the same common form. A breadboard or stripboard is only a drawing and has no height: measure it and type it as a Reference board.
 
-- The wall is 2 mm and the gap around a board 1 mm, unless changed. A mounting plate has no gap. A 100 × 70 mm board therefore gets a case of 106 × 76 mm, and the slider's 74 × 66 mm plate one of 78 × 70 mm.
+- The wall is 2 mm and the gap around a board 1 mm, unless changed. A mounting plate has no gap, so a printed plate may need some filing. A 100 × 70 mm board therefore gets a case of 106 × 76 mm, and the slider's 74 × 66 mm plate one of 78 × 70 mm.
 - The inside height is the standoffs, the board, its tallest part and 2 mm of room.
-- A standoff stands under every mounting hole, for a screw or a heat-set insert. A board without holes rests on corner supports.
-- The lid snaps on or is screwed, with the clearance of the member's printer.
+- A standoff stands under every mounting hole, for a screw or a heat-set insert. A board without holes rests on corner supports. They carry it, and nothing holds it down.
+- The lid snaps on or is screwed, with the clearance of the member's printer. The snap is a ridge around the lid, because the hooks of Snap fit would stand in the way of the board. Screws need posts, and the case is wider there.
 - A 30 or 40 mm fan gets a grille and screw holes in the lid.
@@ -9,3 +9,5 @@
 
-All values are filled in from the start, and the preview shows both bodies with the lid lifted. The case is one step in History and follows the board when it changes.
+All values are filled in from the start, and the preview shows both bodies with the lid lifted. The case is one Enclosure step in History, with its lid as a step in the lid's own part, and follows the board when it changes.
+
+**What is not checked.** The case fits the sizes HackCAD has for the board. It does not check the real board, the housing of a plug, or whether the board goes in past ports that reach into a wall. Parts whose height is not known are named. The dialog says all of this before OK.
 
```
