---
id: R-LIB-011
title: Publish a project as a sample and start from it
status: active
version: 0.21.1
rev: 2
page: REQ.LIB
slot: reqs
order: 11
requires: [R-LIB-008]
source: [SRC-45, F-LIB-3.AC7, F-LIB-3.AC4, F-LIB-3.C3]
constrained_by: [A-LIB-1, A-FILE-1, A-UI-1, A-DOC-1]
design: [DLG-LIB-02, SCR-LIB-03.E1, SCR-LIB-03.E2, SCR-LIB-03.E3, SCR-LIB-03.S1, SCR-LIB-03.S2, SCR-LIB-03.I1, SCR-LIB-03.I2]
hash: 76880089b4a1
pins: [specification@0.20.18]
refs: [A-DOC-1, A-FILE-1, A-LIB-1, A-UI-1, R-LIB-008]
---

C1: A-LIB-1 MUST store a sample as a complete copy of the project with title, description, owner, picture and project type, in the member's own gallery or the space's.
C2: A-FILE-1 MUST include copies of linked files and leave out the parts that the member did not tick (motion study, print plates, pin map), the undo list and the member's paths.
C3: A-LIB-1 MUST apply the approval rule of R-LIB-008 to samples for the space.
C4: A-UI-1 MUST show the samples on the start screen with picture, title, owner and type, with a filter by type.
C5: A-DOC-1 MUST open a sample as a new project without a file name, and never write to the sample.
C6: A-UI-1 MUST show on the start screen, when the space folder cannot be reached or has not answered within 5 s, the built-in samples, the member's own samples and "Space samples are offline", and no sample of the space.
V1: A project is published, opened from the gallery, changed and saved.
