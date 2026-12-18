**Requirement.** Pointing at a rule, in the Constraints list or at its glyph, makes the geometry it ties together stand out: its curves are drawn thick in the hover colour on a soft halo, its points become dots, and everything else in the sketch steps back to a third of its strength. The rule's glyph and its row light together. It shows at once and goes when the pointer leaves.

**Rationale.** The developer found the highlight too subtle to notice (SRC-38). It was the same line redrawn 3.5 px wide in a light blue, over free geometry that is itself blue and 2 px wide, so it differed by little more than a shade. Width, a halo, dots and the dimming of the rest make it a difference of shape and brightness, which also reads without colour (UXR-SHELL-002 C2).

**Notes for the builder.** The geometry that a rule ties is found as for R-SKT-017 C4 (`SketchMarks::draw`, the lit layer). The dimming is the opacity of the other layers of the sketch canvas and the marks, not a veil over the view, so the bodies behind a sketch are not dimmed. Conflicting rules stay at full strength (R-SKT-018 C7).

**Verification.** The layers of a sketch with a hovered rule are read for widths, colours and opacities in each theme; a greyscale screenshot shows the tied geometry apart from the rest.

- TC-1 (Qt Test): Hovering a row makes its geometry stand out.
- TC-2 (Qt Test): Hovering a glyph does the same, and the row lights.
- TC-3 (Qt Test): Every theme, and without colour.
