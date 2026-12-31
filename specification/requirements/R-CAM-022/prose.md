**Requirement.** A casting is not a block. The grip is checked on the shape that really sits in the vise, and the clamps are part of what the simulation avoids.

- The toolpath engine must let the member choose spoilboard and clamps, a vise with soft jaws, or tape, and place clamps or pick the gripped face.
- The simulation must work out the contact area between the jaws and the stock body itself, not its bounding box.
- The simulation must warn when the contact is less than 50% of the jaw's area, when the gripped wall is thinner than 6 mm, or when the gripped face is an as-cast surface that is not flat within 0.5 mm, naming the cause and the value.
- The simulation must warn when a clamp or a jaw stands on a registration pin or where its hole is drilled, naming both, and when a vise holds a blank that is placed on registration pins.
- The toolpath engine must require the member to confirm a grip warning for this setup before posting, and must ask for the confirmation again when the stock, the part, the face, the workholding or a registration pin changes.
- The toolpath engine must ask for confirmation when no workholding has been chosen, when tape is chosen, and when a clamp or the gripped face is still missing, and must not treat missing workholding as a passed check.

**Rationale.** Soft jaws on a casting are a guess today (UF-43, SRC-22#p21). It is a warning and not a block, because HackCAD cannot measure clamping force. The three limits are assumed.

**As built.** A clamp is a box with its place on the blank, its two sizes and its height; a new one starts at 40 x 20 mm and 15 mm above the blank, which is a start to type over and not the size of a real clamp. Placed clamps need no confirmation unless one stands on a registration pin, and the text says that only the member can tell whether they hold tight. The jaws are 100 x 25 mm until other sizes are typed, and count as 50 mm thick (**assumed**); a surface within 0.5 mm of a jaw counts as touching it. What the vise looks like below its jaws is not known. The contact is measured on the blank as cast or as delivered; when the setup itself cuts at the jaws, a reason says that this is not counted. The job tells whether each setup is confirmed, and posting refuses a job with a setup that is not (#96).

**Verification.** GoogleTest with the as-cast plate and modified copies. The side plate in soft jaws on its rib side passes, and a thin flange does not.
