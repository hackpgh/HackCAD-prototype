---
id: F-VIEW-7
title: Measure
status: active
version: 0.8.1
rev: 1
page: FEAT.VIEW
slot: features
order: 7
source: [SRC-32, SRC-18#p28]
requires: [F-VIEW-1]
hash: 5222893045ef
pins: [definition@0.10.1]
refs: [UC-1, UC-2]
---

G1: A member can check a size in the model at any time, without drawing or changing anything.
C1: A distance, an angle or a radius can be read from anything the member clicks: points, edges, faces, and the lines and circles of a visible sketch. Must.
C2: The measurement is between two picks, or of a single pick: the length of an edge, the radius and diameter of a round one. Must.
C3: It works within one part and between different parts and reference bodies. Must.
C4: A measurement is a reference value only; the model, its history and its exports do not change. Must.
C5: The value can be copied. Should.
AC1: Two opposite corners of a 40 x 20 x 10 mm box measure 45.83 mm apart, with 40, 20 and 10 mm shown along X, Y and Z (UC-1).
AC2: A single click on the edge of an 8 mm hole shows a diameter of 8 mm and a radius of 4 mm (UC-1).
AC3: Two holes show the distance between their centres as well as the gap between their edges (UC-1).
AC4: The gap between two parts of an assembly can be measured where they stand (UC-2).
AC5: After any number of measurements the project has no new history step and no unsaved change (UC-1).
N1: The reference guide lists this tool (SRC-18#p28); no iteration of the V1 plan had it, the developer added it as necessary (SRC-32), and it is built (#144).
