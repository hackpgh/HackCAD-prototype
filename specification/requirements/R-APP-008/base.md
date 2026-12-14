---
id: R-APP-008
title: Crash recovery by replay
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 8
source: [F-APP-2.AC2, F-APP-2.AC3, F-APP-2.C4, SRC-15#p57]
constrained_by: [A-DOC-1, A-UI-1]
design: [DLG-SHELL-02, FL-SHELL-02, UC-SHELL-02]
requires: [R-APP-002, R-APP-007]
hash: 7d63b8a811d7
---

C1: A-DOC-1 MUST append every committed command, undo and redo to a journal file, and hand it to the operating system before reporting the command as done.
C2: A-DOC-1 MUST restore a document after a crash from its last recovery copy or saved file plus the journal entries made since, including the undo list those entries create.
C3: A-DOC-1 MUST ignore an incomplete last entry, and stop at the first entry that cannot be replayed, keeping the document as it was just before and reporting how many entries were left out.
C4: A-UI-1 MUST offer recovery at the first start after a crash, with "Restore", "Open last saved version" and "Decide later", before any project can be opened.
C5: A-UI-1 MUST open the saved file unchanged on "Open last saved version" and then delete the recovery data, and keep the recovery data on "Decide later".
C6: A-DOC-1 MUST recognise a project that is open in another running HackCAD and MUST NOT offer to recover it.
V1: A process killed at a random moment loses no command that had been reported as done.
<!-- file: TC-1.md -->
---
id: TC-1
title: Kill at a random moment
verifies: [C1, C2]
---

GoogleTest, core; 50 runs with fixed seeds.

**Given** a child process that executes random commands, undos and redos and prints each ID once it is reported as done, with autosave set to 2 s.
**When** the child is killed without warning after 1 to 10 s and its document is recovered.
**Then** in every run the recovered document equals a reference built from the printed IDs, or from those plus one more, and 10 undos give the expected earlier states.
<!-- file: TC-2.md -->
---
id: TC-2
title: Damaged journal
verifies: [C3]
---

GoogleTest, core.

**Given** a journal of 20 entries, once with the last entry cut in half, and once with entry 15 changed to refer to a feature that does not exist.
**When** each is recovered.
**Then** the first gives the document after 19 entries and reports none left out; the second gives the document after 14 and reports 6 left out.
<!-- file: TC-3.md -->
---
id: TC-3
title: The three choices
verifies: [C4, C5]
---

Qt Test, shell.

**Given** recovery data for `bracket` with 7 changes since the last save.
**When** the app starts and "Decide later" is clicked; it restarts and "Restore" is clicked; then, with fresh data, "Open last saved version" is clicked.
**Then** the dialog names "bracket" and "7 changes" each time and the start screen's buttons are disabled behind it; after "Decide later" the data still exists; after "Restore" the project shows "Unsaved changes"; after the last, the document equals the saved file and the data is gone.
<!-- file: TC-4.md -->
---
id: TC-4
title: A second window is not a crash
verifies: [C6]
---

GoogleTest, core.

**Given** process A with `bracket.hackcad` open and unsaved changes.
**When** process B starts and looks for recoverable projects, before and after A is killed.
**Then** B finds none while A runs, and finds `bracket` afterwards.
<!-- file: prose.md -->
**Requirement.** Every finished change, undo and redo is added to a journal before the app reports it as done. After a crash the project is rebuilt from the last recovery copy (or the saved file) plus the journal, including the undo list. A half-written last entry is ignored. If an entry cannot be replayed, recovery stops just before it and says how many changes were left out. At the first start after a crash, the app asks before anything else: "Restore", "Open last saved version" or "Decide later". Choosing the saved version opens it exactly as saved and deletes the recovery data; deciding later keeps it. A project that is simply open in another HackCAD window is not treated as crashed.

**Rationale.** Autosave alone can lose up to a minute. The journal closes that gap (SRC-15#p57).

**Verification.** A GoogleTest harness that kills a child process, and a Qt Test of the dialog.
