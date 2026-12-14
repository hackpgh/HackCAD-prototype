---
id: TC-2
title: Faulty and hostile files
verifies: [C2, C3, C4]
---

GoogleTest.

**Given** files with an unknown step type, without an ID, with a size for a setting that does not exist, with an embedded script, with a link to a web address, and one of 25 MB.

**When** each is loaded with network access watched.

**Then** each is refused with its own reason, no process is started, and no connection is opened.
