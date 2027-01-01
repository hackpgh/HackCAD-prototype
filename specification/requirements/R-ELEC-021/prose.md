**Requirement.** While the project is open, HackCAD watches the linked file. Within 2 s of a finished save it loads the board again and updates everything that is built on it. The same check is made when the project is opened. If the content is the same, nothing happens.

A reload starts only at these two moments and by the Reload button. The system tells the app that the file changed; there is no regular check, so on a network drive that reports no changes the reload comes when the project is opened again. A changed 3D model file alone starts none. While another tool or a sketch is open, the new board waits until it is closed. A reload is one undo step; undoing it does not load the file again, and steps that could be redone are gone after it. A path that came from another computer is not opened until Reload is clicked.

Parts, pads, holes and connectors keep their identity, through KiCad's own identifiers or, for STEP files, by position and size. Joints therefore stay attached, and an opening in the case moves as far as its connector did.

A banner says what changed: "Controller board reloaded from KiCad: 2 parts moved, 1 hole added." Show changes lists the items. If something the case relied on was removed, the feature that used it turns red and the banner names it.

If the file is missing or half written, the last good board stays. The banner then says so and offers Locate file, or the reload is tried again at the next change.

**Rationale.** The link is only worth having if a board revision does not break the case (SRC-15#p45). Saying what changed lets the member look at the right place. The 2 s and the matching distance are assumed.

**Verification.** Core tests compare two versions of a board and check joints and openings; until openings for ports are built (R-ELEC-027), a cut with the connector's body stands for the opening. A shell test overwrites the linked file while the app is open.
