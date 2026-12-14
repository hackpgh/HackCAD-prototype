---
id: TC-5
title: When the file or a part of the data is missing
verifies: [C2, C3, C7]
---

GoogleTest, core, and Qt Test, shell.

**Given** projects left behind by a crash, with a recovery copy and a change after it: one whose file is gone, one with a damaged journal line before the copy, and one whose journal ends before the copy; and one whose file was changed before there was a copy.
**When** each is restored.
**Then** the first two give the document at the crash, and the third the document of the copy; the last gives an error, in the dialog too, and its recovery data stays.
