---
id: SCR-SKETCH-04.CR-6
target: SCR-SKETCH-04
kind: correction
version: 0.12.5
date: 2026-12-18
issue: "#239"
summary: "as built (#239): a radius and a diameter of one circle are one kind and a reference that is there counts too, its click saying it is measured; the two-item hint; R-SKT-023 TC-3 adds the clashing width as a rule, since the Dimension tool places a width the halves decide as a reference"
pins: [definition@0.7.0]
from: 2f6922674a34
to: dfe77813c442
---

## Clauses

@ S6 edit
~ state already sized: the picked items already have a size of the kind the mouse points at (the same length, distance, diameter or [-radius,-]{+radius of the same circle,+} or the angle between the same two [-lines)-]{+lines), driving or reference+} → no ghost; that size's label is lit as on hover and the hint bar says "Width already has a size, 105. Click to change it"
@ I7 edit
~ a click in S6 opens E3 on the size that is there and adds [-none;-]{+none, or says "This size is measured, so it can't be typed" when that size is a reference;+} a click in S7 places a reference, S3, with no value field; neither opens DLG-SKETCH-03, which stays for a typed value the shape cannot take, a rule added later, Make driving and a changed parameter

## Files

(none)
