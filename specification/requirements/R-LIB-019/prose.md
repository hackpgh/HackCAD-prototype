**Requirement.** With a sketch open, the details of a library part offer its shape, seen from three sides, in place of inserting it. The member adds it to the sketch as lines that can be edited, or shows it as a reference, and places it with the pointer. Dropping a card on the canvas asks the same two questions. The part itself does not come into the project.

**Rationale.** A pocket for a nut or an opening for a module needs the shape of the part, not the part (SRC-44). The question of copy or reference is the one that sketches already ask, so there is one thing to learn. A copy does not follow the library, because a cutout that changed by itself after a library update would be a surprise.

**Verification.** Both routes are walked in the window.

- TC-1 (Qt Test): A nut pocket from the library rail.
- TC-2 (Qt Test): A card dropped on the sketch, as a reference.
- TC-3 (Qt Test): Turning, mirroring and Esc.

Snapping only chooses where the shape is put down. No rule comes with it, so a nut that was snapped to a point can still be dragged away; a member who wants it to stay there adds a Coincident rule.
