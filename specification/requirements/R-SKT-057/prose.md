**Requirement.** While a sketch is open, the model behind it cannot be picked: its faces, edges and bodies do not light up and are not selected, and a click on them is a click on the empty canvas. The tools that take edges or faces of the model as references are the exception, for as long as they are on; so is Measure, which reads the model and selects nothing. The face the sketch lies on is tinted in the colour that planes have.

**Rationale.** With no tool on, a click beside the sketch's shapes went through to the model and selected the face behind it, although no sketch command works on a face; what happened next was undefined (SRC-44). The tint uses the plane colour at the strength it has for a selected sketch's plane, because no shape, region, reference or conflict of a sketch uses that colour.

**Verification.** Clicks, hover and layers are read from the view.

- TC-1 (Qt Test): Clicks on the model select nothing.
- TC-2 (Qt Test): The reference tools still pick.
- TC-3 (Qt Test): The tint of the sketch's face.
