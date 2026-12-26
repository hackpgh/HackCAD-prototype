---
id: FL-SKETCH-09
title: Use a library part's shape for a cutout
status: active
version: 0.17.1
rev: 0
maturity: draft
area: SKETCH
hash: 1cec8180d970
serves: [F-SKT-13]
realizes: [UC-SKETCH-11]
pins: [definition@0.12.1]
---

N1: start "Open a library part's details while a sketch is open" [SCR-LIB-01] → N2
N2: action "Pick the size and the side it is seen from; tick With inner edges for holes" [SCR-LIB-01] → N3
N3: decision "Added how?" → N4 "Add to this sketch" | N5 "Show as reference" | N7 "card dragged onto the canvas"
N4: action "Put its lines on the pointer; they come with their rules" [SCR-LIB-01] → N6
N5: action "Put a violet dashed reference on the pointer" [SCR-LIB-01] → N6
N6: decision "Placed?" → N8 "click or Enter" | N9 "Esc"
N7: decision "Choose the side, and copy or reference" [DLG-SKETCH-05] → N4 "add" | N5 "reference" | N9 "Esc"
N8: end "The shape is in the sketch; the project has no new part"
N9: end "Nothing is added"
