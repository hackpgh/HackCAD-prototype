**Requirement.** Select faces and mark them as machined, with how smooth they must be: Ra 0.8, 1.6, 3.2 (the default) or 6.3 µm, or another value. All selected faces are marked in one step. Marked faces get a pale green tint and a small finish symbol, which can be turned off in the view menu. The mark changes no geometry and stays on its face when the part is edited; if a cut divides the face, both pieces keep it. A list shows the marked faces. The casting tools, the CNC job and the drawing read the marks.

**Rationale.** Marking once drives three later steps (SRC-22#p22). The four finish values are the common ones for milling and turning; only 3.2 is in the source.

**Verification.** GoogleTest for storage, Qt Test for the view.
