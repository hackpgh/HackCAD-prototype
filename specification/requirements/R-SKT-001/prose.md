**Requirement.** The sketch solver works on points, lines, arcs, circles and ellipses. Each has an ID that never changes, so that rules, regions and later features can refer to it. It solves thirteen kinds of geometric rule: coincident, horizontal, vertical, parallel, perpendicular, tangent, equal, symmetric, midpoint, concentric, collinear, on curve and lock. It also solves sizes: length, horizontal, vertical and shortest distance, radius, diameter and angle. The tools for placing sizes come later (R-SKT-028).

A solution meets every rule to within 1e-6 mm or 1e-6 rad. If none is found in 100 iterations, the solver says so and the geometry stays as it was. A rule given the wrong kind of items, such as Concentric on two lines, is rejected before solving. The same input always gives the same result. The tolerance and the iteration limit are assumed values; the sources give none.

**Rationale.** Everything else in the sketcher (colours, arrows, the conflict card) is only as good as the solver beneath it. Leaving geometry untouched on failure is what lets the app say "nothing changes until you choose".

**Verification.** After solving, each rule is measured on the returned geometry and lies within tolerance; a failed or rejected solve returns the input geometry.

- TC-1 (GoogleTest): Each constraint type holds after solving.
- TC-2 (GoogleTest): IDs survive solving and a round trip.
- TC-3 (GoogleTest): An impossible set leaves geometry alone.
- TC-4 (GoogleTest): Same input, same output.
- TC-5 (GoogleTest): Wrong item types are rejected.
- TC-6 (GoogleTest): Sizes are solved.
