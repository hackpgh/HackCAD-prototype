**Requirement.** A shop drawing says in its title block how exact the part must be where nothing else is written: "Unless stated: ±0.1 mm, angles ±0.5°", or ±0.005 in for inch drawings. The member can change it for a sheet. Dimensions with their own tolerance or fit keep it. Each face marked as machined carries the finish symbol with its roughness, such as Ra 3.2, once, in a view that shows the face from the side. Removing the mark removes the symbol. A cone, a ball or a slanted face is not a line or a circle in any view, so it gets no symbol; the tool Finish symbol says how many marked faces are without one. Small text on the sheet names the standard of the symbols, so that the shop knows how to read them.

**Rationale.** ±0.1 for machined faces is the value in SRC-22#p19. The inch and angle values are assumed, as common shop defaults. The template for castings, with two tolerances, is in R-MACH-009.

**Verification.** GoogleTest on the sheet's contents.
