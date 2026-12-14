---
id: DLG-LIB-03
title: Measure from my plate
status: active
version: 0.1.0
rev: 0
area: LIB
maturity: draft
serves: [F-LIB-1]
satisfies: [F-LIB-1.AC5]
source: [SRC-15#p25, SRC-18#p34, SRC-20#p11]
hash: 7c43420408ef
pins: [definition@0.2.0]
---

E1: Shape | Round or Rectangular | picture with numbered places to measure.
E2: Size | diameter, or width, height and corner radius | —
E3: Thickness | value | —
E4: Holes | number, bolt-circle diameter or X and Y of each, hole size | "Measure from edge to edge of opposite holes" helps with the bolt circle.
E5: Centre opening | diameter | optional.
E6: Name | field | "My router plate".
E7: Live picture | plate drawn to scale | the place to measure next is highlighted.
S1: incomplete: Save is off and the missing measure is named.
S2: holes outside the plate: the holes are red, "This hole is outside the plate".
I1: entry: Measure from my plate on the Router bases shelf.
I2: Tab moves through the measures in the order of the numbers in the picture.
I3: "Edge to edge" accepts the outer distance of two opposite holes and works out the bolt circle.
A1: every measure has a text description.
<!-- file: prose.md -->
A short guided form: which shape, which sizes, where the holes are. The result goes to My library as a normal part.
