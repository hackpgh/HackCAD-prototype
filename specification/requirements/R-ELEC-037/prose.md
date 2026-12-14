**Requirement.** Cables, such as the handheld's display cable, are reference parts with a thickness and a smallest bend radius. A cable runs as a smooth curve between its connectors, and its points can be moved. Design check reports a bend that is too tight ("Display cable bends to 8 mm. It needs at least 12 mm.") and a cable that runs through a part. For a moving machine this is checked at both ends of the travel too.

When one end of a wire moves, HackCAD asks whether it hangs free or runs in a cable chain. A chain is sized from the travel and the cables in it: the bend radius is the smallest of 18, 28 and 38 mm that all cables allow, and the length is half the travel plus π times the radius plus 20 mm, in whole 10 mm links. The slider's 500 mm of travel with a cable that bends to 15 mm needs a chain with an 18 mm radius and 33 links (330 mm). The wires in the chain get its length in the wiring list.

**Rationale.** A cable that bends too tightly in a moving axis breaks after some time (SRC-27#p20). The length formula is the usual one for a chain whose fixed end is at the middle of the travel; it, the three radii and the 20 mm are assumed, because the source only names travel and bend radius.

**Verification.** Core tests check bends and chain sizes. A shell test does the cable question of step 19 of the slider.
