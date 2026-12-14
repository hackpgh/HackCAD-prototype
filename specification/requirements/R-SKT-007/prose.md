**Requirement.** When Sketch is used on a face that is hard to draw on, HackCAD offers alternatives beside the click instead of refusing:

- **A narrow face.** Its shorter side is under 3 mm. On a body made in this project, a face also counts as narrow when its shorter side is under one eighth of its longer side.
- **A face turned away.** It is seen at more than 80° from straight on.
- **A curved face.**

For the first two, the Top, Front and Right planes are offered, each moved to pass through the clicked point, with the plane that faces the member best at the top. Use this face anyway is offered as well. For a curved face, the offer is the plane that touches it at the clicked point, or a projected sketch: a flat sketch that remembers the curved face its shapes will be projected onto. Closing the offer makes no sketch.

The limits of 3 mm, one eighth and 80° are assumed. The one-eighth rule leaves out inserted parts because SRC-27 step 9 sketches straight onto a long, thin rail.

**Rationale.** SRC-23 step 7 needs the offer on a cabinet's front strip, and UF-05 generalises it. A member does not need to know what a datum plane is to get past it.

**Verification.** The offer appears for each unsuitable fixture face and for none of the suitable ones.

- TC-1 (GoogleTest): Which faces are narrow.
- TC-2 (Qt Test): The cabinet strip.
- TC-3 (Qt Test): Turned away.
- TC-4 (GoogleTest): Tangent plane on a cylinder.
- TC-5 (GoogleTest): A projected sketch remembers its face.
