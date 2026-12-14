**Requirement.** Choose Use here ▸ Copy on a sketch's card and place it like a library part: click a face, pick an anchor (its origin, a named point or a centre), and move it. It snaps to points, edges and centres. Rotate 90° (R) turns it anticlockwise, Mirror (M) flips it left to right, Enter accepts and Esc cancels. The placement can be changed later in the same way.

The copy has its own lines, rules and sizes. Changing one does not affect the other, and a note records where it came from. Sizes that use a parameter still use it. Lines that were projected in the source become ordinary lines, locked in place, because the copy sits somewhere else.

**Rationale.** SRC-28 gives the reason for placing by face and anchor: in other programs members struggle to move a copied sketch. How projected lines and parameters are treated is assumed; the sources do not say.

**Verification.** A copied sketch is placed turned and mirrored; its coordinates are compared, and then each side is edited.

- TC-1 (Qt Test): Turned and mirrored.
- TC-2 (GoogleTest): Independent.
- TC-3 (GoogleTest): Change the placement.
- TC-4 (GoogleTest): Parameters and projected lines.
- TC-5 (Qt Test): Cancel.
