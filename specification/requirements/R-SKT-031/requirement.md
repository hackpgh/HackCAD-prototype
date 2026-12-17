---
id: R-SKT-031
title: Driving and reference dimensions
status: active
version: 0.10.27
rev: 3
page: REQ.SKT
slot: reqs
order: 31
source: [F-SKT-8.C7, F-SKT-8.AC4, F-SKT-8.AC9]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-024, R-SKT-025, R-SKT-028]
design: [SCR-SKETCH-04.S1, SCR-SKETCH-04.S2, SCR-SKETCH-04.S3, SCR-SKETCH-04.S4, SCR-SKETCH-04.E7]
hash: 38df6e476d1e
pins: [specification@0.10.28]
refs: [A-SOLV-1, A-UI-1]
---

C1: A-SOLV-1 MUST enforce a driving dimension, and only measure a reference dimension.
C2: A-SOLV-1 MUST update every reference dimension after each solve.
C3: A-UI-1 MUST show a driving number in ink, a value from one parameter in purple as name = value, a formula in purple with its value, a reference in grey brackets, and a conflict in red with a warning triangle.
C4: A-UI-1 MUST open the value field when a driving dimension is double-clicked, and show "This size is measured, so it can't be typed" when a reference is.
C5: A-UI-1 MUST offer Make reference on a driving dimension and Make driving on a reference; a reference made driving keeps its measured value.
C6: A-SOLV-1 MUST handle a reference that is made driving as a new constraint, so that a clash opens the conflict card.
C7: A-UI-1 MUST show the live value of each dimension that changes while geometry is dragged.
C8: A-UI-1 MUST say in the hint bar "The other sizes give ‹value› already, so it only measures" when a size that the others already give is placed, and show it as a reference in brackets.
V1: One sketch with all five states is read for its colours, its text and what each state enforces.
