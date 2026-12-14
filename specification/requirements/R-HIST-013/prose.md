**Requirement.** While an earlier step is open, an amber banner above the viewport says which one: "Editing step 3 of 9 · Sketch 1". M counts every step of the part, also suppressed ones. The same step has an amber frame in the History bar. Back to latest commits the change, closes the step and goes to the end of the history. If the step cannot be built with its current values, HackCAD first asks whether to keep or discard them (assumed; the sources do not cover this case). The last step needs no banner. All changes made in a step's panel while it is open are undone together; inside an open sketch each action is its own undo step.

**Rationale.** Members lose track of being in the past, which is the main complaint about rolled-back editing (SRC-28#p5). One clear sign and one way out solve it.

**Verification.** A script opens every step of a nine-step part.
