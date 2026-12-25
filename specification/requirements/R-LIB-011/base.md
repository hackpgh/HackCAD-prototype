---
id: R-LIB-011
title: Publish a project as a sample and start from it
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 11
requires: [R-LIB-008]
source: [F-LIB-3.AC4, F-LIB-3.C3]
constrained_by: [A-LIB-1, A-FILE-1, A-UI-1, A-DOC-1]
design: [DLG-LIB-02, SCR-LIB-03.E1, SCR-LIB-03.E2, SCR-LIB-03.E3, SCR-LIB-03.S1, SCR-LIB-03.S2, SCR-LIB-03.I1, SCR-LIB-03.I2]
hash: 5224d735f211
pins: [specification@0.20.18]
---

C1: A-LIB-1 MUST store a sample as a complete copy of the project with title, description, owner, picture and project type, in the member's own gallery or the space's.
C2: A-FILE-1 MUST include copies of linked files and leave out the parts that the member did not tick (motion study, print plates, pin map), the undo list and the member's paths.
C3: A-LIB-1 MUST apply the approval rule of R-LIB-008 to samples for the space.
C4: A-UI-1 MUST show the samples on the start screen with picture, title, owner and type, with a filter by type.
C5: A-DOC-1 MUST open a sample as a new project without a file name, and never write to the sample.
C6: A-UI-1 MUST show only built-in samples and "Space samples are offline" when the space library cannot be reached.
V1: A project is published, opened from the gallery, changed and saved.
<!-- file: TC-1.md -->
---
id: TC-1
title: There and back
verifies: [C1, C2, C5]
---

GoogleTest.

**Given** a project with a linked STEP file, a motion study, a pin map and 40 undo steps.

**When** it is published without the pin map, opened from the gallery, changed and saved elsewhere.

**Then** the sample contains the STEP data and the study, but no pin map, no undo steps and no path of the member; the new project had no file name; the sample's bytes have not changed.
<!-- file: TC-2.md -->
---
id: TC-2
title: Gallery and approval
verifies: [C3, C4]
---

Qt Test with a temporary space folder.

**Given** four samples of different types, and a fifth waiting for approval.

**When** the start screen is opened and the filter set to 3D print.

**Then** four cards with picture, title and owner, then only those of the type; the fifth is not shown to other members.
<!-- file: TC-3.md -->
---
id: TC-3
title: Offline
verifies: [C6]
---

Qt Test.

**Given** a space folder that does not answer.

**When** the start screen is opened.

**Then** the built-in samples and "Space samples are offline" are shown.
<!-- file: prose.md -->
**Requirement.** A saved project can be published as a sample with a title, a description and a picture. Motion study, print plates and pin map go along if ticked. Linked files are copied in; the undo list and folder names of the member are not. Samples for the space go through the same approval as parts. The start screen shows the samples with a filter by project type. "Start from this" opens a new project without a file name; saving asks for a place, and the sample never changes. Without the network the built-in samples remain.

**Rationale.** A whole project teaches more than a single part, as the flying toaster shows (SRC-24#p25). File paths may contain a member's name and do not belong in a shared file.

**Verification.** A round trip through the gallery.
