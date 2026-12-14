**Requirement.** Every body has a filament slot, starting at slot 1. A face can have its own slot, which wins over the body's for that face only. The slot stays on its face when the model is edited; if the face disappears, the slot goes with it and the rebuild says so. Changing to a printer with fewer slots loses nothing: the body is marked "slot 3 is not on this printer". On the Print tab everything is drawn in its slot's colour. Members assign a slot by dragging a filament onto a body or face, picking a swatch in the body's right-click menu, or pressing the slot's number with a body selected. Each way is one step to undo.

**Rationale.** Colour on faces lets embossed text print in black on a silver body without a separate part (SRC-24#p22). Faces need persistent names so that an edit does not recolour the wrong one. Starting at slot 1 is assumed.

**Verification.** GoogleTest for storage and rebuild, Qt Test for the three ways to assign.
