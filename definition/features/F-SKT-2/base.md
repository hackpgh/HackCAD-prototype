---
id: F-SKT-2
title: Sketch tools
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 2
source: [SRC-15#p14, SRC-16#p12, SRC-18#p18, SRC-18#p19, SRC-18#p33, SRC-20#p7, SRC-20#p8, SRC-22#p7, SRC-24#p8, SRC-24#p10, SRC-24#p11, SRC-25#p4, SRC-27#p10]
requires: [F-SKT-1]
hash: 4a416186f8b8
pins: [definition@0.8.0]
---

G1: A member can draw the flat outline of a real part quickly, with the shapes that makers use.
C1: Must: draw lines, arcs, circles, rectangles (from two corners or from the centre), slots, polygons, ellipses and splines (SK-2).
C2: Must: round a sketch corner, offset curves by a distance, trim and extend, mirror across a line, and repeat shapes in a linear or circular pattern (SK-2).
C3: Must: accept typed sizes while a shape is being drawn.
C4: Must: show which closed regions can be made solid.
C5: Must: turn any item into a construction helper that guides other geometry and makes no face.
AC1: A centred rectangle typed as 42 by 42 is exactly 42 × 42 mm with its centre on the origin (UC-1). (SRC-25#p4, step 3)
AC2: An ellipse drawn from its centre with axes typed as 50 and 30 measures 50 × 30 mm (UC-1). (SRC-24#p11, step 10)
AC3: Two slots, 30 × 6 mm and 16 mm apart, are drawn and shown as two closed regions (UC-1). (SRC-24#p8, step 7)
AC4: A shape mirrored across the centre line stays a mirror image when the original's size changes (UC-2). (SRC-20#p8, step 6)
AC5: An outline offset inward by 6 mm stays 6 mm away everywhere when the outline changes (UC-2). (SRC-22#p7, step 5)
AC6: A closed outline is shaded as soon as its last point joins its first; an outline that crosses itself is not shaded and the crossing is named (UC-1).
AC7: A patterned shape has the stated number of copies at the stated spacing, and editing the original changes every copy (UC-2).
N1: Sculpted organic shapes stay with Blender; the spline is for curves such as a trim line (SRC-18#p18).
N2: The Ellipse tool comes from the usability additions in SRC-18#p33 and SRC-24#p11; SRC-15's SK-2 does not list it.
<!-- file: prose.md -->
**Problem.** A part starts as a flat outline. Drawing it line by line, then repairing gaps and copies by hand, is where beginners lose most of their time.

**Change.** HackCAD draws the shapes makers use directly: lines, arcs, circles, rectangles from a corner or the centre, slots, polygons, ellipses and splines. Sizes can be typed while drawing. Corners can be rounded, outlines offset, stray pieces trimmed, and shapes mirrored or repeated. Mirrored, offset and patterned shapes keep following the original.

Closed shapes shade, which shows that they can be pushed or pulled into a solid. A helper (construction) line guides other geometry without making a face.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Draw a closed outline at exact sizes
---

**Actor.** A member drawing the first shape of a part.

**Precondition.** A sketch is open.

**Goal.** Get a closed outline with the sizes written on a napkin sketch.

**Outcome.** The outline has the typed sizes, is shown as a closed region, and can be made solid.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Build a shape from copies
---

**Actor.** A member whose part is symmetrical or repeats itself.

**Precondition.** One half, one outline or one hole is already drawn.

**Goal.** Draw it once and get the other half, the parallel outline or the row of holes.

**Outcome.** The copies exist and follow the original when it changes.
