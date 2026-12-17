---
id: R-SKT-021
title: The status bar names what is missing
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 21
source: [F-SKT-4.C2, F-SKT-4.AC2, F-SKT-4.C4, F-SKT-4.AC4]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-002]
design: [SCR-SKETCH-01.E8, SCR-SKETCH-01.S3, UXR-SKETCH-004.C3]
hash: 9e525b6d96bc
pins: [specification@0.10.15]
---

C1: A-SOLV-1 MUST list the free quantities of a sketch in this order: width, height, length, diameter, radius, angle, position; and include a quantity only when fixing it, after those already listed, would lower the remaining freedom.
C2: A-SOLV-1 MUST count a free position as one thing, named "position" when both directions are free, and "horizontal position" or "vertical position" when one is.
C3: A-UI-1 MUST show "N things free: …" for a free sketch, "1 thing free: …" for a single one, "Fully defined" for a defined one and "Two rules disagree" for a conflict.
C4: A-UI-1 MUST name at most three things and then "and N more".
C5: A-UI-1 MUST name the item as well, such as "Circle 2 diameter", when the sketch has more than one shape.
C6: A-UI-1 MUST select and highlight the free items when the text is clicked.
C7: A-DOC-1 MUST let a feature use the regions of a sketch that is not fully defined, without asking.
V1: The sentence is compared for each step from a free to a defined rectangle.
