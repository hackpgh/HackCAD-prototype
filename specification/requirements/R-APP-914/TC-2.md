---
id: TC-2
title: A sample opens, rebuilds and stays untouched
verifies: [C3, C4]
---

**Given** the SHA-256 of each of the nine sample files.
**When** each is opened and rebuilt without its cache, `travel` in the camera slider is raised by 100 mm, and the project is closed without saving.
**Then** no feature has failed and no reference is lost, before or after the change; the slider's rail is 100 mm longer; the project had no file name; and all nine hashes are unchanged.
