---
id: DLG-LIB-03
title: Measure from my plate
status: active
version: pending
rev: 2
area: LIB
maturity: draft
serves: [F-LIB-1]
satisfies: [F-LIB-1.AC5]
source: [SRC-15#p25, SRC-18#p34, SRC-20#p11]
hash: e9934bb17f33
pins: [definition@0.12.3]
---

E1: Shape | Round or Rectangular | changes which sizes are asked for and the picture.
E2: Size | diameter, or width, height and corner radius | square corners have the radius 0.
E3: Thickness | value | every measure takes a length in any unit, or a sum of lengths.
E4: Holes | number from 1 to 12, hole size, and either "On a bolt circle" with its diameter or "By X and Y" with both for each hole, measured from the middle of the plate | "Measure from edge to edge of opposite holes" helps with the bolt circle.
E5: Centre opening | diameter | optional.
E6: Name | field | "My router plate", or the next free name after it ("My router plate 2").
E7: Live picture | plate drawn to scale with the numbers of the measures | the place to measure next is highlighted; before there is a size it shows an example plate.
S1: incomplete: Save is off and a line under the form names the first missing measure and how to take it, "Next: 3 Hole size · …".
S2: holes outside the plate: the holes are red in the picture, "This hole is outside the plate", and Save is off.
S3: name taken: "The library already has a part with this name · Choose another one", and Save is off.
I1: entry: Measure from my plate on the Router bases shelf.
I2: Tab moves through the measures in the order of the numbers in the picture.
I3: "Edge to edge" accepts the outer distance of two opposite holes and works out the bolt circle, which is shown under it; it is off for an odd number of holes, which has no opposite ones.
I4: Save puts the plate into My library with the source "Measured by me" and the date, closes the dialog and shows the part on its shelf; Cancel saves nothing.
A1: every measure has a text description, and so has the picture.
