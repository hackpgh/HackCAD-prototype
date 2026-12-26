---
id: SCR-SKETCH-06
title: Sketches panel
status: active
version: 0.17.1
rev: 5
area: SKETCH
serves: [F-SKT-10, F-SKT-11 (E5 S3 S4), F-APP-6 (I2 I4)]
satisfies: [F-SKT-10.AC1, F-SKT-10.AC2, F-SKT-11.AC3, F-SKT-11.AC4, F-APP-6.AC1, F-APP-6.AC6, F-SKT-10.AC6]
source: [SRC-41, SRC-15#p30, SRC-18#p21, SRC-28#p8, SRC-28#p9]
maturity: draft
hash: 51c75c70a421
pins: [definition@0.12.1]
refs: [DLG-SKETCH-05, SCR-MODEL-01]
---

E1: Sketches tab | beside the Model tree tab | shows every sketch in the project
E2: Filter row | part, tag, and Used / Not used | filters combine
E3: Sketch card | a thumbnail (the sketch seen straight on, drawn at 160 × 110 and shown at half that size), the name, the part and "Used 3 times", "Used once" or "Not used" | a row of a list; a click selects it
E4: Choices with a sketch open | Add to this sketch, Show as reference | under the list, for the selected card, while a sketch is open; not for the open sketch itself; hovering one shows in the canvas what it would do; a choice that cannot be made is grey with the reason as its hover text (S5)
E5: Choices with no sketch open | Use here ▸ Copy, Use here ▸ Linked | under the list while a card is selected and no sketch is open; Linked is grey with the hover text "Linked copies are not built yet"; Copy asks for a face in the hint row, then places the copy as E6 says
E6: Placement handles | the list Anchor (Centre of the outline, Centre of circle n, Point n, Origin), a Rotate 90° button, a Mirror button, OK | in the hint row while the copy is placed; the ghost follows the pointer by its anchor and snaps to the face's edges, their ends, its centre and its origin
S1: state empty: no sketches → "No sketches yet · Click a face and press S to draw one"
S2: state no match: filters hide everything → "No sketch matches" and the button Clear filters
S3: state would loop: a link would point back to its own part's later steps → the card is grey for Linked, with the hover text "This would make a loop: Sketch 4 is built from Plate"
S4: state linked elsewhere: deleting a sketch that others link to → "3 parts link to this sketch", with Unlink all and delete, and Cancel
S5: state reference refused: the selected sketch is built from the open one, or shows it as a reference already and that has not been moved → Show as reference is grey with the reason, such as "Case openings is built from this sketch"; Add to this sketch stays
I1: entry: the Sketches tab; Tags… in a sketch's right-click menu (SCR-MODEL-01.E2) gives it tags, separated by commas, which E2 offers
I2: double-click the name on a card to rename the sketch in place, as SCR-MODEL-01.I6 says; F2 or Rename in the card's right-click menu (SCR-MODEL-01.E2) does the same
I4: Enter on the selected card, or Edit sketch in its right-click menu, opens the sketch for editing
I3: during placement R rotates by 90°, M mirrors, A takes the next anchor, a click or Enter accepts and Esc cancels; the hint row reads "Click or Enter places it · R turns, M mirrors, A next anchor · Esc ends it"
I5: dragging a card onto the canvas of an open sketch opens DLG-SKETCH-05 at the drop point; the open sketch's own card, and any card while no sketch is open, is not accepted there
A1: cards are a list read as "Case openings, sketch in Case, used 3 times"
