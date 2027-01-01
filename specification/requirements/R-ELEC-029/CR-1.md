---
id: R-ELEC-029.CR-1
target: R-ELEC-029
kind: correction
version: pending
date: 2027-01-01
issue: "#122"
summary: "As built (#122): what counts as the case, how part and opening are kept together and in which cases they cannot be turned round, and what is not checked"
from: 5afbfa1b92a1
to: c130f7582c63
---

## Clauses

@ C1 edit
~ A-REND-1 MUST show the outline of the project's case around the board in Board view as a violet dashed reference labelled REF, or, before a case exists, an outline 10 mm outside the [-board.-]{+board; the case is what Enclosure or Cutout made for this board and every drawn body that covers at least a third of it, seen from above.+}
@ C2 edit
~ A-ELEC-1 MUST keep this outline out of the board's copper, {+design check, +}exports and snapshot.
@ C3 edit
~ A-ASM-1 MUST position the selected part from a picked opening of the case: [-centred-]{+with the middle of its outline+} on [-it-]{+the+} [-for-]{+middle of+} a window, and [-concentric -]with [-it-]{+its+} [-for-]{+own centre on the axis of+} a round hole, as a [-positioning-]{+relation+} [-constraint-]{+to+} [-(F-ASM-4)-]{+the opening+} that is [-linked-]{+kept+} [-to-]{+with+} the [-opening.-]{+placement of the part.+}
@ C4 edit
~ [-A-SOLV-1-]{+A-ELEC-1+} MUST keep the part aligned with the opening when the case [-changes.-]{+changes, in the same undo step, and leave it where it is when the opening is no longer found.+}
@ C5 edit
~ A-ASM-1 MUST record for each relation between a part and the case which side drives, starting with the one that existed first, and reverse it on request: Case → Part positions the part, Part → Case positions the [-opening.-]{+opening by moving the sketch it was cut from. An opening that Cutout made for a part follows that part always.+}
@ C6 edit
~ A-ASM-1 MUST refuse a relation or a reversal that would make a part and the case depend on each other, with `drive_cycle` and both names, and change [-nothing.-]{+nothing; likewise a reversal when the opening has no sketch of its own, with what to do instead.+}
@ C8 insert after C7
+ A-ELEC-1 MUST offer only openings that are parallel to the board, where the case was drawn, and not where an assembly puts it.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -7,3 +7,3 @@
 GoogleTest.
-Given a case with a 110 × 66 mm window and a display on a board, when the display is placed from the window, then the centres agree to within 0.001 mm and the direction is Case → Part.
+Given a case with a 110 × 66 mm window and a display on a board (a module stands in for it: the library has no display yet, #124), when the display is placed from the window, then the centres agree to within 0.001 mm and the direction is Case → Part.
 When the window is moved by 5 mm, then the display has moved by 5 mm.
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: No loops
-verifies: [C6]
+verifies: [C5, C6]
 ---
@@ -7,2 +7,3 @@
 GoogleTest.
-Given a case width that follows the display's position (Part → Case), when the display is placed from a window that depends on that width, then the result is `drive_cycle` with both names and nothing has changed.
+Given a window that follows the display (Part → Case) and a second window drawn on the top of the case, whose middle moves with the first, when the display is placed from the second window, then the result is `drive_cycle` with both names and nothing has changed.
+Given an opening that Cutout made for a button, when that button is placed from it, then the result is `drive_cycle` too.
--- a/TC-3.md
+++ b/TC-3.md
@@ -3,3 +3,3 @@
 title: Ghost and chip (S6 step 4)
-verifies: [C1, C2, C7]
+verifies: [C1, C2, C4, C7, C8]
 ---
@@ -9 +9,2 @@
 When a display is selected, Place from case and the window are clicked, then its chip reads "Case → Part"; a click on the arrow makes it "Part → Case".
+When the window is moved by 5 mm, then the display is 5 mm further on without another click, and one Undo takes both back.
--- a/prose.md
+++ b/prose.md
@@ -1,6 +1,8 @@
-**Requirement.** While parts are placed on a board, the outline of the case is shown around it as a violet dashed reference, so the member can judge where hands and edges will be. Before there is a case, an outline 10 mm outside the board stands in. It is only a guide and never becomes part of the board.
+**Requirement.** While parts are placed on a board, the outline of the case is shown around it as a violet dashed reference, so the member can judge where hands and edges will be. Before there is a case, an outline 10 mm outside the board stands in. It is only a guide and never becomes part of the board. What counts as the case is worked out: a case or opening that HackCAD made for this board, or a drawn part that covers a third of the board or more.
 
-Place from case positions a part from the case. The member selects the display and clicks the screen window, and the display is centred on it. A button is put concentric with its round opening. The relation is kept: when the window moves, the display moves too, and automatic layout leaves it alone.
+Place from case positions a part from the case. The member selects the display and clicks the screen window, and the display is centred on it. A button is put concentric with its round opening. The relation is kept: when the window moves, the display moves too, and it cannot be dragged away until the member lets go of the case. A display is centred by its outline; HackCAD does not know where the picture on it is (#124). When the opening is gone, the part stays where it was and HackCAD says so.
 
-Each such relation has a driving side, shown on its chip. "Case → Part" means that the opening positions the part. "Part → Case" means that the part positions the opening. The side that existed first drives. A click on the arrow reverses it. A choice that would make both depend on each other is refused with both names.
+Each such relation has a driving side, shown on its chip. "Case → Part" means that the opening positions the part. "Part → Case" means that the part positions the opening. The side that existed first drives. A part that is placed on an opening therefore follows it, and an opening that Cutout made for a part follows the part. A click on the arrow reverses it, for an opening that was cut from a sketch of its own; otherwise HackCAD says what to change. A choice that would make both depend on each other is refused with both names.
+
+**What is not checked.** The case counts where it was drawn. When an assembly puts it somewhere else, the openings are not where the board sees them. Openings in a sloped wall are not offered. Whether the part is the right height for the opening is not looked at here; Cutout shows that for controls.
 
```
