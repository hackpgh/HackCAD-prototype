**Requirement.** When a sketch is brought into the one being edited, HackCAD always asks what is meant. This is so for the buttons on the card and for dragging the card onto the canvas.

- **Add to this sketch** copies the lines, with their rules and sizes. They become ordinary lines to edit.
- **Show as reference** shows them in violet dashes. They are there to line up with and never become part of the sketch.

Hovering a choice previews it in place. Neither is marked as the usual one. Esc, or a click elsewhere, adds nothing.

**As built.** The two choices stand under the list of cards, for the selected one, and in the chooser that a dropped card opens at the pointer. Both preview while hovered, and a choice that cannot be made is grey and says why. The sketch comes in where it lies in the project, seen square to the open sketch, and not at the drop point. Dropping a card while no sketch is open does nothing.

The copy is merged: its formulas are kept, edges that were projected from other parts become lines locked where they are, and references that the source itself shows are left out. A click beside the chooser closes it and does nothing else.

**Rationale.** UF-108 is a Must. A wrong guess in either direction is expensive: lines that turn up in the cut, or a copy that does not follow.

**Verification.** Each route leads to the question, and the document is unchanged until it is answered.

- TC-1 (Qt Test): Drop and choose.
- TC-2 (Qt Test): Leave without choosing.
- TC-3 (Qt Test): From the card.
- TC-4 (Qt Test): Shown already.
