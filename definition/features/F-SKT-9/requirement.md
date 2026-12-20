---
id: F-SKT-9
title: Sketch text
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 9
source: [SRC-15#p14, SRC-15#p15, SRC-18#p18, SRC-18#p25, SRC-23#p12, SRC-24#p22]
requires: [F-SKT-2]
hash: 7fb03cebffd4
pins: [definition@0.10.1]
---

G1: A member can put words on a part, such as button labels, and cut or raise them like any other shape.
C1: Should: place a line of text in a sketch and turn it into closed outlines that can be extruded or engraved (SK-5, text part).
C2: Should: let the member choose the font and the height, and change the words later (SK-5, text part).
AC1: Typing STOP gives closed outlines of those four letters at the chosen height, and the holes inside O and P stay open (UC-1). (SRC-23#p12, step 11)
AC2: Changing the words later updates what was made from them, without placing the text again (UC-1).
AC3: A project with text opens with the same outlines on a computer that lacks the font (UC-1).
N1: Only sketch text is in scope for 1.0. Equation curves, the other half of SK-5, are post-1.0 backlog.
N2: Cutting or raising the outlines, also on curved faces, belongs to F-FEAT-11.
