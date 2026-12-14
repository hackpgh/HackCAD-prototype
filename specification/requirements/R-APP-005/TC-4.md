---
id: TC-4
title: A failed save harms nothing
verifies: [C4, C5]
---

GoogleTest, core, with a file layer that can be told to fail.

**Given** an existing project file and a changed document.
**When** saving fails after half the bytes with "disk full", then with "no permission", and then the process is killed during the write.
**Then** each time the project file's checksum is unchanged, the first two errors name the reason, and after the failures no temporary file is left in the folder.
