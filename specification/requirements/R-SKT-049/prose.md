**Requirement.** The Dimension tool never puts a second size on a shape (SRC-38). When the picked items already carry the size the mouse points at, the tool lights that size instead of a ghost and a click opens it for a new value. When the other sizes and rules already decide the value, the ghost is shown before the click as a reference in grey brackets, and the click places it as a reference, which only measures. Either way nothing is added that could clash, so the conflict card does not open for a size the tool places.

**Rationale.** The developer found that a shape that was already dimensioned took a second size, which then clashed. The conflict card explains a clash after the fact; it is better that the tool does not make one. A reference is still useful, to read a size that follows from the others (F-SKT-8.AC4), so the redundant case places one rather than refusing.

**What stays with the conflict card.** A typed value the shape cannot take (a triangle side longer than the other two together), a rule added to geometry that sizes already fix, Make driving on a reference (R-SKT-031 C6), and a parameter whose new value clashes. These are clashes no pick can foresee.

**Notes for the builder.** C3 asks the solver about a candidate constraint without adding it: the redundancy test that already turns a placed size into a reference (R-SKT-031 C8) can run on a copy, or on the Jacobian rank with and without the candidate. "The same kind" compares the constraint type and the entities, in either order. C4 is checked when the kind or the items change, not on every mouse move.

**As built (#239).** The first click on a shape picks it as before; the state of C1 or C5 shows while the mouse chooses the kind, and the click that would place the size does what C2 or C6 says. A radius and a diameter of the same circle count as one kind, so a circle with a radius is not given a diameter beside it; a size that is there as a reference counts too, and its click says that it is measured. C3 counts the sketch's degrees of freedom with and without the candidate (the rank of the solver's equations, `sketch::freedoms`): a candidate that takes none away is already decided. On a sketch of 200 entities the answer takes about 25 ms in an optimised build.

**Verification.** For a line with a length, a rectangle with its width on the top edge, a circle with a diameter and two lines with an angle, each second pick is read for its ghost, hint and what the click adds; the conflict card never opens.

- TC-1 (Qt Test): A size that is there is offered to change.
- TC-2 (Qt Test): A size the others decide is placed as a reference.
- TC-3 (Catch2): The solver tells a determined value without changing the sketch.
- TC-4 (Qt Test): The conflict card stays for typed values.
