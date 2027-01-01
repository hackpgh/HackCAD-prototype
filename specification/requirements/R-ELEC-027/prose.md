**Requirement.** Wherever a port faces a wall and is within 3 mm of it, the case gets an opening of the port's shape, 1 mm larger on every side. A 9 × 3.2 mm USB-C port gets 11 × 5.2 mm. This works in the Enclosure dialog, and with Cutout, set to Ports, for a shell the member has modelled, such as the back of the handheld.

Every port is listed. One that does not reach the wall is shown with its distance and gets no opening. So is one whose height nobody knows: HackCAD does not guess. One that is not wanted can be turned off. Openings move with their ports.

A card socket can have a finger notch, a half-round dip 12 mm wide and 6 mm deep, so the card can be pressed. Parts that run warm, such as motor drivers, get vent slots in the lid above them.

**What is not checked.** The openings fit the sizes HackCAD has for the ports. The housing of a plug is larger than the port and is not known, and whether the board can be put in past a port that reaches into the wall is not checked. The dialogs say so.

**Rationale.** Openings that come from the ports cannot be in the wrong place, and the 1 mm is the tutorial's clearance (SRC-19#p18). A push-push card cannot be released without room for a finger (UF-64). The 3 mm reach and the notch and slot sizes are assumed.

**Verification.** Core tests measure openings, move a port and add a notch. A shell test cuts the handheld's ports as in step 15.
