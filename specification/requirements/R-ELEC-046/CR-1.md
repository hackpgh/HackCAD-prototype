---
id: R-ELEC-046.CR-1
target: R-ELEC-046
kind: correction
version: pending
date: 2027-01-02
issue: 133
summary: "As built (#133): lines of up to 30 steps stay lines, places are kept from the first move on, a symbol keeps its distance from others, boxes are not turned, and more than 500 parts stand in rows; what the symbols were drawn after and what is not confirmed"
from: 4adb257a8828
to: 002b023b794d
---

## Clauses

@ C2 edit
~ A-ELEC-1 MUST group the controller's pins in its symbol by function: power, ground, analog, digital and bus [-pins.-]{+pins, and the rest under "Other".+}
@ C3 edit
~ A-ELEC-1 MUST replace a line by a net label at each end when it would cross more than 3 other lines or be longer than {+both +}half the drawing's [-width.-]{+width and 30 steps of its grid.+}
@ C4 edit
~ A-ELEC-1 MUST let a symbol be moved on a 2.54 mm grid, and turned, with its lines following, as one undoable command that does not touch the [-netlist.-]{+netlist, and refuse a place where its area and that of another symbol would be less than 3 steps apart, with the name of that symbol; a box is not turned.+}
@ C5 edit
~ A-ELEC-1 MUST keep the position of every symbol in the [-project,-]{+project once one was moved or Tidy layout was used,+} unaffected by changes on a board or [-breadboard.-]{+breadboard, and place a part that is added later without moving the others.+}
@ C8 insert after C7
+ A-ELEC-1 MUST put the parts of a circuit of more than 500 in rows, with net labels in place of lines, and refuse to move them with a sentence that says why.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: Positions last
-verifies: [C4, C5, C7]
+verifies: [C4, C5, C7, C8]
 ---
@@ -9 +9,3 @@
 When Tidy layout is run and undone, then R1 is where it was moved to.
+When R1 is moved onto U1, then it is refused and U1 is named.
+Given a circuit of more than 500 parts, when one is moved, then it is refused with the reason.
--- a/prose.md
+++ b/prose.md
@@ -1,6 +1,8 @@
-**Requirement.** The schematic gets a proper layout: supply at the top, ground at the bottom, the controller in the middle with its pins grouped by function, inputs on its left and outputs on its right. Lines that would be long or cross many others are replaced by matching net labels.
+**Requirement.** The schematic gets a proper layout: supply at the top, ground at the bottom, the controller in the middle with its pins grouped by function, inputs on its left and outputs on its right. Lines that would be long or cross many others are replaced by matching net labels. In a small drawing a line of up to 30 steps stays, because it is easier to follow than two labels.
 
-Symbols can be moved and turned to tidy the drawing, and their lines follow. The positions are kept in the project, and nothing that happens on a board or breadboard disturbs them. Tidy layout starts over, after a question.
+Symbols can be moved and turned, with the mouse or with the arrow keys and R, and their lines follow. From the first move on the positions of all symbols are kept in the project, and nothing that happens on a board or breadboard disturbs them. Until then the drawing is worked out from the circuit each time, so a new connection to the controller can arrange it anew. Controllers and other boxes can be moved but not turned. A symbol cannot be put on or close to another one. Tidy layout starts over, after a question.
 
-Symbols are ANSI to start with, as used in the US. IEC symbols can be chosen for the project; R1 then changes from a zigzag to a box.
+Symbols are ANSI to start with, as used in the US. IEC symbols can be chosen for the project; R1 then changes from a zigzag to a box. Parts without a symbol of their own are a box with named pins in both styles.
+
+A circuit of more than 500 parts is too large for a drawing that can be read at a glance. Its parts stand in rows, with net labels only, and cannot be moved. Tidy layout works beside the window and can be stopped.
 
@@ -8,4 +10,4 @@
 
-**Rationale.** This completes the first drawing of R-ELEC-015. The schematic is generated from nets, so moving a symbol is only a matter of looks (SRC-28#p15). When a line becomes a label is assumed.
+**Rationale.** This completes the first drawing of R-ELEC-015. The schematic is generated from nets, so moving a symbol is only a matter of looks (SRC-28#p15). When a line becomes a label is assumed, and so is the limit of 500 parts. The ANSI shapes follow IEEE Std 315-1975 by way of redrawings that name clause and page (checked 2026-12-30). IEC 60617 itself was not read: the IEC shapes follow the symbol library of KiCad 10.0.9, pictures on Wikimedia Commons and the numbers listed by the German Wikipedia (checked 2027-01-01). Not confirmed are the sign for pushing at a button, the number of the motor symbol and the second contact of the change-over switch in IEC, and in ANSI the motor, the supply bar and the flag of a net.
 
-**Verification.** Core tests check the order of symbols and that positions persist. A shell test moves a symbol and changes the style.
+**Verification.** Core tests check the order of symbols, that positions persist, and with positions at random that no line touches one of another net. A shell test moves a symbol and changes the style.
```
