**Requirement.** While a shape is drawn, HackCAD adds the rules the member most likely means:

- A line within 3° of level or upright becomes horizontal or vertical.
- A point within 8 pixels of another point joins it. Failing that, it takes the middle of a line, or lies on a curve.
- On a sketch that lies on a face of a body, a point also joins the corners of that face, the middles of its edges, the centres of its round edges and holes, or lies on an edge.
- A point near the origin is locked there, unless another point is already near.
- A circle or an arc drawn through a point stays on it.
- An arc that continues a line becomes tangent to it.
- A line that meets another within 3° of parallel or square takes that rule, if it is not already level or upright.

Each rule's mark shows faintly during the drawing. Holding Alt turns all this off, except for the joins that hold the new shape and a chain of lines together. A rule that is already implied, or that would clash, is never added. What was there before stays where it is, unless the rule needs it to give way a little, such as when the last side of a hand-drawn outline closes it. At an interface scale of 200 % the 8 pixels are 16.

The 3° and the 8 pixels are assumed values; the sources say "drawn nearly flat".

**The body stays linked (C13).** A point that was caught at a corner is exactly on it, not nearly, so no ledge is left beside it. The edge comes into the sketch as a projected construction line, with a rule that ties the point to it. When the body changes, the point follows, as with an edge that was projected by hand; Break link ends that. An edge that nothing in the sketch uses is not kept. Only the edges of the sketch's own face count, and what was drawn in the sketch wins over them, so a crowded sketch gets few surprises. Faces that are not flat, edges of other forms, and dragging a finished point do not catch the body.

**Rationale.** Most rules in a good sketch are the obvious ones. Adding them automatically, and visibly, removes work without hiding anything.

**Verification.** Lines at 2.9° and 3.1° are drawn, with and without Alt, and the rules that were added are compared.

- TC-1 (Qt Test): Nearly level.
- TC-2 (Qt Test): Alt draws as is.
- TC-3 (GoogleTest): Order of preference.
- TC-4 (GoogleTest): Tangent and square.
- TC-5 (GoogleTest): Nothing redundant.
- TC-6 (GoogleTest): The origin.
- TC-7 (GoogleTest): Through a point.
- TC-8 (GoogleTest): The last side of an outline.
- TC-9 (Qt Test): The reach at 200 %.
- TC-10 (GoogleTest): A typed size comes first.
- TC-11 (GoogleTest and Qt Test): The corners of the body.
- TC-12 (GoogleTest): Only what is meant.
- TC-13 (GoogleTest): The body changes, and no ledge.
