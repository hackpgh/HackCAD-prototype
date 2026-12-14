---
id: TC-3
title: Replace, cancel, fail
verifies: [C7]
---

Qt Test, shell, with a slow file layer that can fail.

**Given** existing files with the same names.
**When** the export runs and "Keep both" is chosen; a second one is cancelled half-way; a third fails with "disk full".
**Then** the old files are unchanged throughout; the first adds files ending in `-2`; after the other two no new or partial file exists; and the last message names the folder and "disk full".
