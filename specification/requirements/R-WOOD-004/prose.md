**Requirement.** An arrow on the part shows which way the grain runs, from the moment the rectangle is drawn. The two choices are named by the part's own sides, for example "along the 20 in side" and "along the 14 in side"; for a square they are called length and width. The direction belongs to the part and turns with it. It starts as the sheet's own grain. For a material without grain the panel says so. The width of the saw's cut (kerf) and whether to keep the grain direction come from the space's saw profile. It ships as "Table saw" with 1/8 in and grain kept; each setting has a one-line explanation.

**Rationale.** "Along width" was ambiguous before the part existed (SRC-20#p27, UF-29). The 1/8 in kerf is from SRC-23#p18; a maker gives 0.126 in for a general-purpose table-saw blade (Freud P410, checked 2026-12-26). Thin-kerf blades take 0.083 to 0.106 in (Freud LU83R010 and its other sizes), so a space with one sets its own value.

**As built (#75).** The panel shows kerf and grain handling as lines, not as fields: they are changed in the space's profile. The space folder is read beside the window for at most two seconds; without it the shipped saw counts. The step keeps a copy of the saw. Only the profile with the ID `table-saw` is used.

**Verification.** Qt Test for names and arrow; GoogleTest for storage.
