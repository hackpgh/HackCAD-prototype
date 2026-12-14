---
id: R-APP-007
title: Autosave
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 7
source: [F-APP-2.C3, F-APP-2.AC4, SRC-15#p57]
constrained_by: [A-DOC-1, A-FILE-1, A-UI-1]
design: [SCR-SHELL-04.S1, SCR-SHELL-04.S2]
requires: [R-APP-005]
hash: 683f23faa2ba
---

C1: A-DOC-1 MUST write a recovery copy of every open document that has unsaved changes, 60 s after the first change since the last copy, and repeat this while changes continue.
C2: A-DOC-1 MUST write recovery copies to the member's local application data folder and MUST NOT write to the project file.
C3: A-DOC-1 MUST write recovery copies on a background thread and MUST NOT hold up a command for more than 5 ms to do so.
C4: A-DOC-1 MUST delete a document's recovery copy and journal after a successful save and after a normal close.
C5: A-UI-1 MUST show in the status bar the time of the last recovery copy, and an amber warning with the reason when one cannot be written.
V1: After 60 s of changes a recovery copy exists and the project file is untouched.
<!-- file: TC-1.md -->
---
id: TC-1
title: Copies come every minute and only when needed
verifies: [C1, C2]
---

GoogleTest, core, with a simulated clock.

**Given** a saved project whose checksum is known.
**When** one change is made at 0 s and another at 70 s, and the clock runs to 300 s.
**Then** copies are written at 60 s and 130 s and at no other time, both in the application data folder, and the project file's checksum is unchanged.
<!-- file: TC-2.md -->
---
id: TC-2
title: Autosave does not get in the way
verifies: [C3]
---

GoogleTest, core.

**Given** a document with 2,000 features, and a commands-per-second driver sending a small change every 16 ms.
**When** an autosave starts during the run.
**Then** no command takes more than 5 ms longer than the median of those before the autosave.
<!-- file: TC-3.md -->
---
id: TC-3
title: Cleared when no longer needed
verifies: [C4]
---

GoogleTest, core.

**Given** two open documents with recovery copies and journals.
**When** the first is saved and the second is closed normally with "Don't save".
**Then** neither has a recovery copy or a journal.
<!-- file: TC-4.md -->
---
id: TC-4
title: The member can see it
verifies: [C5]
---

Qt Test, shell, with a simulated clock at 14:32.

**Given** a project with unsaved changes.
**When** an autosave succeeds, and then the folder is made read-only and the next one fails.
**Then** the status bar first shows "recovery copy 14:32" and then an exclamation mark with a text starting "Can't autosave:".
<!-- file: prose.md -->
**Requirement.** While a project has unsaved changes, a recovery copy is written every 60 seconds. It goes to the member's local application data folder, never to the project file. Writing happens in the background and holds up a change for at most 5 ms (assumed limit). The copy is deleted after a successful save or a normal close. The status bar shows the time of the last copy, or an amber warning with the reason if it could not be written.

That autosave uses a separate copy, rather than overwriting the project, is assumed. It lets a member try something and close without saving.

**Rationale.** Autosave must protect work without making decisions for the member or interrupting a drag (AP-1).

**Verification.** GoogleTest with a controllable clock; Qt Test for the status bar.
