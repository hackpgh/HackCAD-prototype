---
id: SCR-SKETCH-06
title: Sketches panel
status: active
version: 0.14.0
rev: 2
area: SKETCH
serves: [F-SKT-10, F-SKT-11 (E5 S3 S4), F-APP-6 (I2 I4)]
satisfies: [F-SKT-10.AC1, F-SKT-10.AC2, F-SKT-11.AC3, F-SKT-11.AC4, F-APP-6.AC1, F-APP-6.AC6]
source: [SRC-41, SRC-15#p30, SRC-18#p21, SRC-28#p8, SRC-28#p9]
maturity: draft
hash: fefb5b8eeff1
pins: [definition@0.9.0]
refs: [SCR-MODEL-01]
---

E1: Sketches tab | beside the Model tree tab | shows every sketch in the project
E2: Filter row | part, tag, and Used / Not used | filters combine
E3: Sketch card | a thumbnail, the name, the part and "Used 3 times" | hover enlarges the thumbnail; drag onto a face or the canvas to use it
E4: Choices with a sketch open | Add to this sketch, Show as reference | on the selected card
E5: Choices with no sketch open | Use here ▸ Copy, Use here ▸ Linked | on the selected card; then pick a face and an anchor
E6: Placement handles | drag, a Rotate 90° button, a Mirror button, OK | on the sketch being placed
S1: state empty: no sketches → "No sketches yet · Click a face and press S to draw one"
S2: state no match: filters hide everything → "No sketch matches" and the button Clear filters
S3: state would loop: a link would point back to its own part's later steps → the card is grey for Linked, with the hover text "This would make a loop: Sketch 4 is built from Plate"
S4: state linked elsewhere: deleting a sketch that others link to → "3 parts link to this sketch", with Unlink all and delete, and Cancel
I1: entry: the Sketches tab, or the search box
I2: double-click the name on a card to rename the sketch in place, as SCR-MODEL-01.I6 says; F2 or Rename in the card's right-click menu (SCR-MODEL-01.E2) does the same
I4: Enter on the selected card, or Edit sketch in its right-click menu, opens the sketch for editing
I3: during placement R rotates by 90°, M mirrors, Enter accepts and Esc cancels
A1: cards are a list read as "Case openings, sketch in Case, used 3 times"
