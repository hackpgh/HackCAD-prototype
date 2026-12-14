**Requirement.** One click brings the sizes typed while modelling onto the sheet. Each appears once, in a view where it is seen at true length, and preferably where its edge is visible and not dashed. Labels never overlap each other or a visible edge; lengths stack outside the part, the first 10 mm away and the next ones 8 mm further. Equal holes or corners share one label with a count, such as 4X Ø6. Sizes of machined faces are placed first. What cannot be placed is listed for the member to drag in. Sizes that are only for reference stay in the model. Importing again adds only what is new, and one undo removes an import.

**Rationale.** The imported values are the ones the member typed, so plan and model always agree (SRC-20#p17). Machined features first comes from SRC-22#p19. Distances are assumed, in line with ISO 129-1's practice.

**Verification.** GoogleTest reads the labels' boxes.
