**Requirement.** Before an STL or 3MF file is written, each body's mesh is checked: every edge must be shared by exactly two triangles that face the same way round, and no triangle may be empty. Points closer than 0.001 mm are joined first. A body that fails is named and not written, and its open edges can be shown in the view. The other bodies are still exported.

**Rationale.** Holes in a mesh show up in the slicer or on the printer, when it costs an evening.

**Verification.** GoogleTest, an independent mesh checker in CI, and the corpus of tutorial models.
