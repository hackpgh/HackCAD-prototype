---
id: TC-3
title: Damaged and hostile files
verifies: [C5, C6]
---

GoogleTest, core.

**Given** a text file renamed `a.hackcad`; a zip without `document.json`; a zip with half of `manifest.json`; a zip with the entry `../../evil.txt`; and a zip whose `document.json` unpacks to 1.1 GB.
**When** each is opened.
**Then** each returns an error naming the file and the cause (the second names `document.json`), no file appears outside the temporary folder, memory use stays under 1.5 GB, and every input file's checksum is unchanged.
