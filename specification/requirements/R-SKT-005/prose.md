**Requirement.** A sketch can be attached to the Top, Front or Right plane, to a datum plane, or to a flat face of any body in the project. That includes bodies of other parts and of library parts such as a rail or a motor. The sketch belongs to the part being worked on; the other part is not changed.

On a face, the sketch's origin is the face's centroid and its normal points out of the body. The X axis runs along the face's longest straight edge, in the positive direction. A face with no straight edge, such as the end of a cylinder, uses the project's X axis, or its Y axis when X is square to the face. The direction and round-face rules are assumed; SRC-15 states only "normal, X along the longest straight edge".

The attachment is stored as a reference to the face, not as a position.
A face that the project cannot name yet is refused, with the reason. An attachment by position would lie on the wrong face after the next change.

On the three origin planes the sketch is seen from the same side as in the view of that name: Top from above with X to the right, Front from the front with X to the right, Right from the right with Y to the right.

**Rationale.** A predictable origin and direction mean that the same face always gives the same sketch axes, so typed positions stay meaningful after a rebuild.

**Verification.** For each fixture face, the reported origin, normal and X axis match the values worked out by hand.

- TC-1 (GoogleTest): Origin and axes on a box face.
- TC-2 (GoogleTest): A round face.
- TC-3 (GoogleTest): A sketch on another part's face.
- TC-4 (GoogleTest): The attachment is a reference.
- TC-5 (GoogleTest): Datum and origin planes.
- TC-6 (GoogleTest): A face without a name.
- TC-7 (GoogleTest): The axes of the origin planes.
