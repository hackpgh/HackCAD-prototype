---
id: TC-1
title: There and back
verifies: [C1, C2, C5]
---

GoogleTest.

**Given** a project with a linked STEP file, a motion study, a pin map and 40 undo steps.

**When** it is published without the pin map, opened from the gallery, changed and saved elsewhere.

**Then** the sample contains the STEP data and the study, but no pin map, no undo steps and no path of the member; the new project had no file name; the sample's bytes have not changed.
