---
id: TC-5
title: Files that cannot be written
verifies: [C5, C6]
---

GoogleTest, core, with the real disk.

**Given** a project file that is write-protected; a folder that does not exist; on Windows a file that another program holds; on macOS and Linux a file that only its owner may read, and a link to it.
**When** a changed project is saved to each.
**Then** the first three fail with "there is no permission", "the file or folder does not exist" and "another program is using the file", and the files are unchanged; saving to the link changes the file it leads to, the link stays a link, and the access rights stay.
