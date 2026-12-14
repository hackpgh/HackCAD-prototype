---
id: DLG-SKETCH-02
title: Constraints that fit the selection
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-3]
satisfies: [F-SKT-3.AC4]
over: SCR-SKETCH-01
source: [SRC-15#p40, SRC-18#p8, SRC-18#p9]
maturity: draft
hash: 40ecb73ab97f
pins: [definition@0.2.0]
---

E1: Constraint list | only those valid for the selection, most likely first | each row shows the glyph, the name, its key and a few words, such as "⊥ Perpendicular · Shift+L · Keeps them at 90°"
E2: Constrain ▾ menu | all constraints in the order of the reference guide | those that do not fit the selection are grey, and their hover text says what to select
S1: state nothing selected: Space → Space repeats the last tool instead, and the list does not open
S2: state no fit: the selection takes no constraint → "Nothing fits these items · Select two lines, or a point and a line"
I1: entry: Space with sketch geometry selected, or a right-click ▸ Constrain
I2: keys: Shift plus C Coincident, H Horizontal, V Vertical, P Parallel, L Perpendicular, T Tangent, E Equal, S Symmetric, M Midpoint, O Concentric, K Lock, X Construction
I3: hovering a row previews the result as a ghost; Enter or a click applies it
A1: typing the first letters of a name jumps to it; the list announces how many constraints fit
<!-- file: prose.md -->
A short list at the pointer for members who know what they want but not what it is called.
