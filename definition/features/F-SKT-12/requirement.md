---
id: F-SKT-12
title: Sketch rulers and origin
status: active
version: 0.11.0
rev: 0
page: FEAT.SKT
slot: features
order: 12
source: [SRC-43]
requires: [F-SKT-1, F-SKT-3]
hash: 4765e04a4c74
pins: [definition@0.12.1]
---

G1: A member can read where anything is in a sketch from the edges of the view, and can choose the point that every measurement in the sketch counts from.
C1: Should: label, along the left and bottom edges of the sketch view, the coordinate of the grid lines in the sketch's own axes and the project's units, following zoom and pan, small and out of the way (SRC-43).
C2: Must: give every sketch an origin point, by default the 0,0 of the plane the sketch lies on (SRC-43).
C3: Must: let the member set a local origin of a sketch by picking a point or typing its coordinates, show it, and set it back to the default (SRC-43).
C4: Must: measure from the sketch's origin the labels of C1, the coordinates the member types and the dimensions to the origin (SRC-43).
C5: Must: keep the origin with its sketch through rebuilds and when the file is saved and opened, and move no shape when it is set (SRC-43).
C6: Should: show the labels of C1 and the origin mark readably in the light, dark and high contrast looks.
AC1: In an open sketch at 100 % and at 200 % interface scale, the bottom edge shows the X value of its vertical grid lines and the left edge the Y value of its horizontal ones, in the project's units, and they follow every zoom and pan (UC-1). (SRC-43)
AC2: On the Front plane the labels name the sketch's axes X and Z, on the Right plane Y and Z, and on the Top plane X and Y (UC-1). (SRC-43)
AC3: A new sketch on the Top plane has its origin at the plane's 0,0, and one on a face has it at the face's centroid, and the labels read 0 at that point (UC-1). (SRC-43)
AC4: Setting the origin of a sketch to the corner of a rectangle by picking it, or typing its coordinates, moves the labels so the corner reads 0, and moves no shape (UC-1). (SRC-43)
AC5: A dimension from a point to the origin, made after the origin was set, reads the distance from the new origin; setting the origin back makes the labels count from the plane's 0,0 again (UC-1). (SRC-43)
AC6: A sketch with a local origin keeps it after a rebuild caused by a change of the model, and after the project is saved and opened again (UC-1). (SRC-43)
N1: As built the rules a sketch already holds, such as Lock position or a point on the origin, keep the point they were made to when the origin is set; only what is made afterwards counts from the new origin.
N2: Nothing here changes where a sketch lies in the model; the local origin is a reference inside the sketch, not an attachment.
