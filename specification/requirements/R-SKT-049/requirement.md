---
id: R-SKT-049
title: The Dimension tool never places a size twice
status: active
version: 0.14.7
rev: 1
page: REQ.SKT
slot: reqs
order: 49
source: [F-SKT-8.C8, F-SKT-8.AC10, F-SKT-8.AC11, SRC-38]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-028, R-SKT-031]
design: [SCR-SKETCH-04.S6, SCR-SKETCH-04.S7, SCR-SKETCH-04.I7]
hash: 593a8057c61a
refs: [A-SOLV-1, A-UI-1, R-SKT-023, R-SKT-028, R-SKT-031]
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST, when the items picked with the Dimension tool already have a dimension of the kind the mouse position chooses (the same length, horizontal or vertical extent, distance, diameter or radius of the same circle or arc, or angle between the same two lines), driving or reference, show no ghost, light that dimension's label, and say in the hint bar "‹item› already has a size, ‹value›. Click to change it", or for two items "‹item› and ‹item› already have a size, ‹value›. Click to change it".
C2: A-UI-1 MUST open the value field on the existing dimension on the click of C1, or say "This size is measured, so it can't be typed" when it is a reference (R-SKT-031 C4), and add no dimension.
C3: A-SOLV-1 MUST tell, for the dimension the ghost of R-SKT-028 C5 would place, whether the other dimensions and rules of the sketch already determine its value, without changing the sketch.
C4: A-SOLV-1 MUST answer C3 within 100 ms of the ghost's kind or picked items changing, for a sketch of 200 entities.
C5: A-UI-1 MUST draw a ghost whose value is already determined (C3) as a reference, grey with its value in brackets, and say in the hint bar "The other sizes give ‹value› already, so this one would only measure", before the click.
C6: A-UI-1 MUST place the dimension of C5 as a reference on the click, open no value field, and not open the conflict card.
C7: A-UI-1 MUST NOT open the conflict card of R-SKT-023 for a dimension placed with the Dimension tool before a value is typed into it.
V1: For a line with a length, a rectangle with its width on the top edge, a circle with a diameter and two lines with an angle, each second pick is read for its ghost, hint, and what the click adds; the conflict card never opens.
