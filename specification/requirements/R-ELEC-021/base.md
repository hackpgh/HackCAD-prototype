---
id: R-ELEC-021
title: Reload a linked board when its file changes
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 21
source: [F-ELEC-1.C2, F-ELEC-1.C3, F-ELEC-1.AC3, F-ELEC-1.AC4, F-ELEC-1.AC7, SRC-15#p45, SRC-16#p22, SRC-19#p5]
requires: [R-ELEC-020]
constrained_by: [A-XCH-1, A-ELEC-1, A-NAME-1, A-EVAL-1, A-UI-1]
design: [SCR-ELEC-04.E2, SCR-ELEC-04.E3, SCR-ELEC-04.E5, SCR-ELEC-04.S2, SCR-ELEC-04.S3, SCR-ELEC-04.S4, SCR-ELEC-04.A1]
hash: 64d4825dc136
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST watch the linked file while the project is open and compare its hash when the project is opened, and start a reload within 2 s after the file has stopped changing.
C2: A-ELEC-1 MUST skip the reload when the content hash is the same as the stored one.
C3: A-NAME-1 MUST keep the ID of every part, pad, hole and connector across a reload by its KiCad identifier, and for a STEP file by matching the same kind of item within 0.5 mm and then the nearest of equal size.
C4: A-EVAL-1 MUST rebuild the features, joints and openings that use the board after a reload, so that an opening moves by the same distance as its connector.
C5: A-ELEC-1 MUST report the difference as counts and lists of parts, holes and connectors that were added, removed, moved (by more than 0.01 mm or 0.1°) or changed in height, and whether the outline changed.
C6: A-EVAL-1 MUST mark a feature whose connector or hole was removed as failed with that item's name, and keep the rest of the model.
C7: A-ELEC-1 MUST keep the last good board when the file is missing or cannot be read, and try again when it changes next.
C8: A-UI-1 MUST show a banner that names the board and what changed, with Show changes and Dismiss, or with Locate file when the file is missing.
V1: After two parts are moved and saved in KiCad the banner says "2 parts moved" and a USB opening has moved with its connector.
<!-- file: TC-1.md -->
---
id: TC-1
title: Same items, new places
verifies: [C2, C3, C4, C5]
---

GoogleTest.
Given a linked board with a joint on hole H2 and a case opening at USB-C connector J1, when a version is loaded in which J1 and U3 moved 4 mm to the right and hole H5 is new, then the report says 2 parts moved and 1 hole added, the joint is still on H2, and the opening has moved 4.00 ± 0.01 mm.
When the same file is loaded again, then nothing is rebuilt.
Given the same two versions as STEP, then all holes keep their IDs.
<!-- file: TC-2.md -->
---
id: TC-2
title: Removed and unreadable
verifies: [C6, C7]
---

GoogleTest.
When a version without J1 is loaded, then the opening feature has failed with the name J1 and the case's other features still build.
When the file is replaced by its first half, then the board is the last good one and the state is "cannot be read"; when the complete file is written again, then the reload succeeds.
<!-- file: TC-3.md -->
---
id: TC-3
title: Banner (S6 step 2b)
verifies: [C1, C8]
---

Qt Test.
Given the project open with a linked board, when the file is overwritten with a version in which 2 parts moved, then within 2 s the banner reads "Controller board reloaded from KiCad: 2 parts moved." and Show changes lists both.
When the file is deleted, then the banner offers Locate file and the board is still shown; picking the file at a new place removes the banner.
<!-- file: prose.md -->
**Requirement.** While the project is open, HackCAD watches the linked file. Within 2 s of a finished save it loads the board again and updates everything that is built on it. The same check is made when the project is opened. If the content is the same, nothing happens.

Parts, pads, holes and connectors keep their identity, through KiCad's own identifiers or, for STEP files, by position and size. Joints therefore stay attached, and an opening in the case moves as far as its connector did.

A banner says what changed: "Controller board reloaded from KiCad: 2 parts moved, 1 hole added." Show changes lists the items. If something the case relied on was removed, the feature that used it turns red and the banner names it.

If the file is missing or half written, the last good board stays. The banner then says so and offers Locate file, or the reload is tried again at the next change.

**Rationale.** The link is only worth having if a board revision does not break the case (SRC-15#p45). Saying what changed lets the member look at the right place. The 2 s and the matching distance are assumed.

**Verification.** Core tests compare two versions of a board and check joints and openings. A shell test overwrites the linked file while the app is open.
