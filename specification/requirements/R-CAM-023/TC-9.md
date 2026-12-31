---
id: TC-9
title: Files left from an earlier post
verifies: [C16]
---

**Runner.** Qt Test (shell)

**Given** a job of two bits that was posted with one file for each bit.

**When** the second operation is deleted, and the job is posted again with Replace.

**Then** the dialog names the second file before and after saving, with "Do not run them", and the file is still there.
