**Requirement.** View ▸ Section slices the view along the front, top or right plane or a picked flat face. The plane can be moved by dragging or by typing an offset, and flipped. Everything on one side is hidden, and the cut faces are filled in the body's colour with diagonal hatching. The slice follows the drag smoothly and is accurate to 0.1 mm for parts up to 500 mm (assumed). Nothing changes in the model, its history or any export. Only what is still visible can be picked. When the panel is closed a chip shows that a section is on; a click on it opens the panel again, where "Close section" ends it.

Section views on drawing sheets belong to F-DRW-2.

**Rationale.** Walls, lips and gaps can be checked before printing. The fit preview uses the same slice (UF-16).

**Verification.** Qt Test that measures the drawn section.
