---
id: R-HIST-013
title: Say which step is being edited and offer the way back
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 13
requires: [R-HIST-008]
source: [F-HIST-4.AC1]
constrained_by: [A-UI-1, A-DOC-1]
design: [SCR-MODEL-04.E1, SCR-MODEL-04.E2, SCR-MODEL-04.S1, SCR-MODEL-04.I1, SCR-MODEL-04.I2, SCR-MODEL-04.A1, SCR-MODEL-02.S6]
hash: 75ee4ef6df45
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST show the amber banner "Editing step N of M · <name>" above the viewport while any step but the last is open, where M counts all steps of the part.
C2: A-UI-1 MUST mark the same step in amber in the History bar.
C3: A-UI-1 MUST offer Back to latest in the banner, which commits valid changes, closes the step and returns to the end of the history.
C4: A-UI-1 MUST ask "Keep the changes to <name>?" with Keep, Discard and Cancel when Back to latest is used while the open step cannot be built.
C5: A-UI-1 MUST NOT show the banner when the last step is edited.
C6: A-DOC-1 MUST join all changes made in one opening of a step's panel into one undo step.
V1: The banner text is compared for each step of a nine-step part.
<!-- file: TC-1.md -->
---
id: TC-1
title: Text and marks
verifies: [C1, C2, C5]
---

Qt Test.

**Given** a part with nine steps, the third a sketch named "Sketch 1", one step suppressed.

**When** each step is opened in turn.

**Then** the third reads "Editing step 3 of 9 · Sketch 1" and has an amber frame in the bar; the ninth shows no banner.
<!-- file: TC-2.md -->
---
id: TC-2
title: Back to latest
verifies: [C3, C6]
---

Qt Test.

**Given** step 4, Shell 1 with a 2 mm wall, is open.

**When** the wall is set to 2.5 and then 3 mm, and Back to latest is clicked; undo is pressed once.

**Then** the part is at the end of its history with a 3 mm wall and no banner; undo gives 2 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: A step that cannot be built
verifies: [C4]
---

Qt Test.

**Given** Shell 1 is open with a wall of 50 mm in a 30 mm part.

**When** Back to latest is clicked and Cancel chosen; then again with Keep.

**Then** after Cancel the panel is still open; after Keep the step is red in the bar and the last good model is shown.
<!-- file: prose.md -->
**Requirement.** While an earlier step is open, an amber banner above the viewport says which one: "Editing step 3 of 9 · Sketch 1". M counts every step of the part, also suppressed ones. The same step has an amber frame in the History bar. Back to latest commits the change, closes the step and goes to the end of the history. If the step cannot be built with its current values, HackCAD first asks whether to keep or discard them (assumed; the sources do not cover this case). The last step needs no banner. All changes made in a step's panel while it is open are undone together; inside an open sketch each action is its own undo step.

**Rationale.** Members lose track of being in the past, which is the main complaint about rolled-back editing (SRC-28#p5). One clear sign and one way out solve it.

**Verification.** A script opens every step of a nine-step part.
