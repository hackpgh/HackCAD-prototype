---
id: SCR-PRINT-02
title: Compare orientations
status: active
version: 0.1.0
rev: 0
maturity: draft
area: PRINT
serves: [F-PRT-3]
satisfies: [F-PRT-3.AC5]
source: [SRC-15#p28, SRC-19#p23]
hash: 22ae124f698c
pins: [definition@0.2.0]
---

E1: Candidate cards | two to six orientations of the selected body | each shows the body standing on the bed, "Finish: smooth / fair / rough", "Supports: none" or an area, and the height
E2: Why line | the recommended candidate | one sentence, such as "Largest flat face down, no supports"
E3: Recommended badge | the best candidate | on one card
E4: Use this | the selected card | commits
E5: Pick a face | — | the member clicks any flat face to lay it on the bed; it is added as a card
S1: state comparing: candidates are being computed → cards appear one by one; the panel stays usable
S2: state only one way: the body has a single stable orientation → one card and "This is the only flat side"
S3: state no flat face: → cards use the most stable resting positions and say "No flat side · expect supports"
I1: entry: select a body on the Print tab and click "Orient"
I2: hover a card → the main view turns the body to that orientation as a ghost
I3: Enter uses the selected card; Esc keeps the orientation the body had
A1: each card is announced as one sentence with finish, supports and height
<!-- file: prose.md -->
Teaches what orientation does by showing two or more choices beside each other (UF-62). The recommended one is marked, never forced.
