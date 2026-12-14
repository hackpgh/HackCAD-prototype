**Requirement.** A casting is not a block. The grip is checked on the shape that really sits in the vise, and the clamps are part of what the simulation avoids.

- The toolpath engine must let the member choose spoilboard and clamps, a vise with soft jaws, or tape, and place clamps or pick the gripped face.
- The simulation must work out the contact area between the jaws and the stock body itself, not its bounding box.
- The simulation must warn when the contact is less than 50% of the jaw's area, when the gripped wall is thinner than 6 mm, or when the gripped face is an as-cast surface that is not flat within 0.5 mm, naming the cause and the value.
- The toolpath engine must require the member to confirm a grip warning for this setup before posting, and must ask for the confirmation again when the stock, the face or the workholding changes.
- The toolpath engine must ask for confirmation when no workholding has been chosen, and must not treat missing workholding as a passed check.

**Rationale.** Soft jaws on a casting are a guess today (UF-43, SRC-22#p21). It is a warning and not a block, because HackCAD cannot measure clamping force. The three limits are assumed.

**Verification.** GoogleTest with the as-cast plate and modified copies. The side plate in soft jaws on its rib side passes, and a thin flange does not.
