---
id: FL-SKETCH-03
title: Bringing a sketch in from the Sketches panel
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-10, F-SKT-11]
realizes: [UC-SKETCH-08, UC-SKETCH-09]
source: [SRC-15#p30, SRC-15#p33, SRC-18#p21]
maturity: draft
hash: 0849810afe9d
pins: [definition@0.2.0]
---

N1: start "A sketch card is picked" [SCR-SKETCH-06] → N2
N2: decision "Is a sketch open?" → N3 "yes" | N6 "no"
N3: decision "Add to this sketch or Show as reference?" [DLG-SKETCH-05] → N4 "add" | N5 "reference" | N11 "Esc"
N4: action "Copy its lines into the open sketch" → N10
N5: action "Show it in violet dashes, REF" → N10
N6: decision "Copy or Linked?" → N8 "copy" | N7 "linked"
N7: decision "Would the link loop?" → N11 "yes" | N8 "no"
N8: action "Pick a face, then an anchor" → N9
N9: action "Drag, turn in 90° steps or mirror; Enter" → N10
N10: end "The sketch is in use"
N11: end "Nothing is added"
<!-- file: prose.md -->
With Linked, a card that would loop is already grey in the panel, so the refusal is seen before it is clicked.
