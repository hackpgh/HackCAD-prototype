**Requirement.** For any library part, at any of its sizes, the core gives the outline seen from the top, the front or the side, on request with the edges seen inside it. It comes with rules and sizes, so that it can be moved and turned but not pulled out of shape. Where a sketch of the part itself has the outline, its own rules are used, so a nut gives a real polygon.

**Rationale.** The library already holds the dimensions a maker needs for a pocket or an opening (SRC-44). A bare set of lines would fall apart at the first drag; with its rules in place, the member only says where it goes. Seen from the side, the same part gives the opening for one that stands on edge.

**Verification.** Shapes are compared with the published sizes and with the bodies.

- TC-1 (GoogleTest): A hex nut from the top and the side.
- TC-2 (GoogleTest): A motor with its inner edges.
- TC-3 (GoogleTest): Every built-in part from three sides.
