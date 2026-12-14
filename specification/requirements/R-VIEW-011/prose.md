**Requirement.** The core answers one question: what is the size of this, or the distance and angle between these two? It uses the exact shape, never the triangles on screen, so a hole's diameter is its true diameter.

- **One pick** gives an edge's length, a round edge's or face's radius and diameter, a flat face's area, or a corner's position.
- **Two picks** give the smallest distance, the two nearest points, and the difference along X, Y and Z.
- **Two round things** also give the distance between their centres or axes.
- **Two straight or flat things** that are not parallel also give their angle, from 0° to 90°, and its other side (45° and 135°). Parallel things give only a distance.
- **Parts in an assembly** are measured where they stand.
- **Touching** things give 0, and the answer says whether the bodies only touch or overlap.

Values are exact to 0.0001 mm and 0.001° for bodies up to 2000 mm. A pick that no longer exists gives an error, not a number. Asking changes nothing in the project.

**Rationale.** Members trust the number and cut to it. Measuring the display mesh would report a round hole as slightly too small. The angle between two faces has two valid readings, so both are returned. The accuracy, the parallel limit and the area of a face are assumed; the reference guide names only distance, angle and radius (SRC-18#p28).

**Verification.** GoogleTest on solids whose sizes are known.
