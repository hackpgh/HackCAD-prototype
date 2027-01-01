---
id: R-ELEC-021
title: Reload a linked board when its file changes
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 21
source: [F-ELEC-1.C2, F-ELEC-1.C3, F-ELEC-1.AC3, F-ELEC-1.AC4, F-ELEC-1.AC7, SRC-15#p45, SRC-16#p22, SRC-19#p5]
requires: [R-ELEC-020]
constrained_by: [A-XCH-1, A-ELEC-1, A-NAME-1, A-EVAL-1, A-UI-1]
design: [SCR-ELEC-04.E2, SCR-ELEC-04.E3, SCR-ELEC-04.E5, SCR-ELEC-04.S2, SCR-ELEC-04.S3, SCR-ELEC-04.S4, SCR-ELEC-04.S6, SCR-ELEC-04.S7, SCR-ELEC-04.A1]
hash: d8ef89c0a911
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-EVAL-1, A-NAME-1, A-UI-1]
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
