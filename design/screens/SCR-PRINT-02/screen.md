---
id: SCR-PRINT-02
title: Compare orientations
status: active
version: pending
rev: 2
maturity: draft
area: PRINT
serves: [F-PRT-3]
satisfies: [F-PRT-3.AC5]
source: [SRC-15#p28, SRC-19#p23]
hash: 2d017556b0b9
pins: [definition@0.11.2]
---

E1: Candidate cards | two to six orientations of the selected body | each shows the body standing on the bed, "Finish: smooth / fair / rough", "Supports: none" or an area, and the height
E2: Why line | the recommended candidate | one sentence, such as "Largest flat face down, no supports"
E3: Recommended badge | the best candidate | on one card
E4: Use this | the marked card | one button under the cards, grey until a card is marked; commits the marked card as one step of undo
E5: Pick a face | — | the member clicks any flat face to lay it on the bed; it is added as the first card and marked
S1: state comparing: candidates are being computed → cards appear one by one; the panel stays usable
S2: state only one way: the body has a single stable orientation → one card and "This is the only flat side"
S3: state no flat face: → cards use the most stable resting positions and say "No flat side · expect supports"
I1: entry: select a body on the Print tab and click "Orient"
I2: hover a card → the main view turns the body to that orientation as a ghost
I3: a click (or Tab to it) marks a card, and the recommended one is marked when the cards appear; Enter, a double click or "Use this" uses the marked card; Esc keeps the orientation the body had
A1: each card is announced as one sentence with finish, supports and height
