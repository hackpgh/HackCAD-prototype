**Requirement.** Offset makes a parallel copy of selected curves at a typed distance: positive goes outward, negative inward. The copy stays linked by one Offset dimension, so it keeps its distance when the original changes. This also works on an outline projected from another part, such as a case drawn 10 mm around a board. Inward, short segments disappear as they shrink to nothing. An offset that would leave nothing is refused with the largest distance that works.

Trim removes the pieces of curves that the pointer passes over, each up to the nearest crossings, while T is held or the tool is on. With Shift it extends a curve to the next one instead. A line whose middle goes stays as two pieces, and a circle becomes an arc. Rules that no longer make sense are removed, and the hint bar says how many.

The number of what was removed is never used again, because the names of regions are made of these numbers. The sketch keeps the highest number it has given out, as soon as that says more than the entities that are left. Files written before this open as they are.

**Rationale.** Offsets build rims, walls and clearances in SRC-19 and SRC-22, and they are only useful if they stay linked. Saying how many rules a trim removed keeps the promise that nothing changes silently.

**Verification.** Offsets are compared with exact parallel outlines, and trimmed sketches with the expected entities and rules.

- TC-1 (GoogleTest): A 6 mm rim inside a plate.
- TC-2 (GoogleTest): A case around a board.
- TC-3 (GoogleTest): Too far inward.
- TC-4 (Qt Test): Trim and extend.
- TC-5 (Qt Test): Rules after a trim.
- TC-6 (GoogleTest): What a trim leaves.
- TC-7 (GoogleTest): IDs are not used again.
- TC-8 (Qt Test): One drag, one step.
