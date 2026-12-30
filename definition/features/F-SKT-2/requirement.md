---
id: F-SKT-2
title: Sketch tools
status: active
version: 0.12.4
rev: 4
page: FEAT.SKT
slot: features
order: 2
source: [SRC-44, SRC-41, SRC-15#p14, SRC-16#p12, SRC-18#p18, SRC-18#p19, SRC-18#p33, SRC-20#p7, SRC-20#p8, SRC-22#p7, SRC-24#p8, SRC-24#p10, SRC-24#p11, SRC-25#p4, SRC-27#p10]
requires: [F-SKT-1]
hash: 36bf0f6e0152
pins: [definition@0.11.1]
refs: [UC-1, UC-2]
---

G1: A member can draw the flat outline of a real part quickly, with the shapes that makers use.
C1: Must: draw lines, arcs, circles, rectangles (from two corners or from the centre), slots, polygons, ellipses and splines (SK-2).
C2: Must: round a sketch corner, offset curves by a distance, trim and extend, mirror across a line, and repeat shapes in a row, a grid or a circular pattern (SK-2).
C3: Must: accept typed sizes while a shape is being drawn.
C4: Must: show which closed regions can be made solid.
C5: Must: turn any item into a construction helper that guides other geometry and makes no face.
C6: Must: keep the values a shape was drawn with that its rules do not hold, such as a polygon's number of sides and the angle it stands at, as properties of the shape that can be changed after it is drawn (SRC-41, SRC-44).
C7: Must: make it plain, while a shape is drawn, that its sizes can be typed (SRC-41).
AC1: A centred rectangle typed as 42 by 42 is exactly 42 × 42 mm with its centre on the origin (UC-1). (SRC-25#p4, step 3)
AC2: An ellipse drawn from its centre with axes typed as 50 and 30 measures 50 × 30 mm (UC-1). (SRC-24#p11, step 10)
AC3: Two slots, 30 × 6 mm and 16 mm apart, are drawn and shown as two closed regions (UC-1). (SRC-24#p8, step 7)
AC4: A shape mirrored across the centre line stays a mirror image when the original's size changes (UC-2). (SRC-20#p8, step 6)
AC5: An outline offset inward by 6 mm stays 6 mm away everywhere when the outline changes (UC-2). (SRC-22#p7, step 5)
AC6: A closed outline is shaded as soon as its last point joins its first; an outline that crosses itself is not shaded and the crossing is named (UC-1).
AC7: A patterned shape has the stated number of copies at the stated spacing, and editing the original changes every copy (UC-2).
AC8: A hexagon drawn by mistake is turned into an octagon by changing its number of sides in its properties; it keeps its centre and its width, and one undo brings the hexagon back (UC-1). (SRC-41)
AC9: While a polygon is drawn, the fields for its sizes look like fields, and a line under them says that a value can be typed and how to move to the next; the number of sides can also be stepped up or down without typing (UC-1). (SRC-41)
AC10: A hexagon drawn with a corner pointing right is turned by 30° in its properties, so that a flat side is on the right; it keeps its centre, its width and its number of sides, and one undo turns it back (UC-1). (SRC-44)
AC11: Where another rule sets the direction of a polygon, its angle is greyed and the line under it names the rule; an angle that the other rules do not allow is refused with the reason (UC-1).
N1: Sculpted organic shapes stay with Blender; the spline is for curves such as a trim line (SRC-18#p18).
N2: The Ellipse tool comes from the usability additions in SRC-18#p33 and SRC-24#p11; SRC-15's SK-2 does not list it.
