**Requirement.** A distance to a slot goes to its centre line, because that is the number a maker knows: where the middle of the track goes. The same holds for a rectangle that runs right across a face from edge to edge, as a T-track slot does. The centre line shows dashed while the distance is placed.

While a slot is being drawn, the fields come in that order: first the width, then the distance from the nearest edge to the centre line. To measure to an edge of the slot instead, select that edge before starting the tool, or hold Ctrl while clicking on it.

The sources say "unless you pick an edge". How an edge is told apart from the slot (selected first, or Ctrl within 4 pixels) is assumed.

**Rationale.** UF-23 is a Must. In SRC-20's review, members had to work out half the slot's width by hand.

**Verification.** The T-track slot of SRC-20 is dimensioned with two typed values, and its edges are where the arithmetic puts them.

- TC-1 (Qt Test): The T-track slot.
- TC-2 (Qt Test): A Slot shape.
- TC-3 (GoogleTest): To the edge on purpose.
- TC-4 (GoogleTest): An ordinary rectangle.
