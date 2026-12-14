**Requirement.** A step that misses a face, edge or corner is not built, not even partly: rounding seven of eight edges without a word would be a silent change. The card on the step lists each missing item in words, for example "Edge between Top face and Side 3 · was made by Extrude 1", and highlights the closest match. There is one exception. A sketch whose face has gone is kept on its last known plane with everything in it, is marked "check", and the steps built on it still work, so nothing the member drew is at risk.

The member can use the closest match, pick another element, or remove the item from a step that takes several. For a likely match the member can confirm it or pick another. While picking, the viewport shows the part as it is just before the failed step, since only those elements can be used, and it accepts only the kind that is needed. If nothing similar exists, the card says so and asks for a click.

A repair stores the new name and description, rebuilds from that step, and is one undo step. Deleting a step that others use is allowed after HackCAD has named those steps; their references then become likely or lost like any other. Lost and likely references are saved with the project and look the same after reopening.

**Rationale.** The sources ask for a repair that re-picks a lost reference with the closest match highlighted (SRC-16#p14, SRC-15#p61) and for a sketch that is flagged, not deleted, when its face disappears (SRC-15#p45). Keeping the sketch usable on its last plane follows from that and is marked, never silent.

**Verification.** A part is broken on purpose and repaired in each way; the file is saved and reopened in the broken state.
