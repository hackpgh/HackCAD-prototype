**Requirement.** A spline is a smooth curve through the points that are clicked; a double-click or Enter ends it. A click on the first point closes it. It passes exactly through each point, has no sudden change in curvature, and can be made tangent to a line at its end. Its points can be dimensioned like any others, and points can be added or removed. Where it joins a line or arc in almost the same direction, it becomes tangent by itself.

Fillet rounds one corner where two lines or arcs meet, with a typed radius that becomes a dimension. The original corner stays as a construction point, so a size measured to the corner keeps its meaning: the length of a side becomes the distance to that point. If the radius is too big, the largest one that fits is shown and nothing is made.

**Rationale.** The spline is for trim lines and other organic curves (SRC-24 step 9). Keeping the corner point stops a fillet from silently changing the width of a part.

**Verification.** A spline is sampled for its points and curvature, and a filleted corner for tangency and radius.

- TC-1 (GoogleTest): A spline goes through its points.
- TC-2 (GoogleTest): Tangent at the end.
- TC-3 (GoogleTest): Add and remove points.
- TC-4 (GoogleTest): Fillet keeps the corner.
- TC-5 (Qt Test): Too large.
- TC-6 (GoogleTest): A length goes to the corner.
- TC-7 (Qt Test): A closed spline.
- TC-8 (GoogleTest): A spline that meets a line becomes tangent by itself.
