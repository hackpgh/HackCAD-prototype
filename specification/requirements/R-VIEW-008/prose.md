**Requirement.** When a part is selected or moving, every part that covers any of it on screen is drawn see-through: a fill of about 12 % in its own colour and dashed edges. The selection stays solid with its blue outline, and all other parts look normal. This follows the camera, the selection and the motion within 0.1 seconds, without flicker. It applies when modelling, assembling and testing motion, and ends when the selection is cleared. The status block says "Parts in front are see-through". A click where the selected part is visible through a faded one picks the selected part, so it can be dragged (assumed).

**Rationale.** In the coffee table tutorial (SRC-26#p14, step 13) the mechanism moves behind the front apron (UF-80).

**Verification.** Image checks on a small assembly.

**As built (#107).** Model and Assembly fade what is in front; the workspace Motion is not built yet. A part counts as in front when it is nearer to the eye than the selection somewhere on the screen, by more than a small margin; a part that was in front keeps its state within that margin, so nothing flickers. In Assembly a placed part fades as a whole, also inside a folded sub-assembly, whose parts count one by one. The search runs beside the window, which never waits for it.
