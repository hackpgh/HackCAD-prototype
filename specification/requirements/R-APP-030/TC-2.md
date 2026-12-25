---
id: TC-2
title: Nothing to offer
verifies: [C1, C5]
---

Framework: Qt Test.

**Given** one damaged file without a recovery copy, and one whose copy is damaged too.

**When** both are opened, and "Open last autosave" is chosen for the second.

**Then** the first has no such choice; for the second the reason is shown, no project opens, and both files and the recovery data are unchanged.
