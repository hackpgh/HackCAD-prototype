---
id: R-APP-008
title: Crash recovery by replay
status: active
version: 0.4.2
rev: 1
page: REQ.APP
slot: reqs
order: 8
source: [F-APP-2.AC2, F-APP-2.AC3, F-APP-2.C4, SRC-15#p57]
constrained_by: [A-DOC-1, A-UI-1]
design: [DLG-SHELL-02, FL-SHELL-02, UC-SHELL-02]
requires: [R-APP-002, R-APP-007]
hash: 11701f620792
refs: [A-DOC-1, A-UI-1]
pins: [specification@0.10.28]
---

C1: A-DOC-1 MUST append every committed command, undo and redo to a journal file, and hand it to the operating system before reporting the command as done.
C2: A-DOC-1 MUST restore a document after a crash from its last recovery copy or saved file plus the journal entries made since, including the undo list those entries create.
C3: A-DOC-1 MUST ignore an incomplete last entry, and stop at the first entry that cannot be replayed, keeping the document as it was just before and reporting how many entries were left out.
C4: A-UI-1 MUST offer recovery at the first start after a crash, with "Restore", "Open last saved version" and "Decide later", before any project can be opened; several projects one after the other, the last one changed first, until one is open or "Decide later" is chosen.
C5: A-UI-1 MUST open the saved file unchanged on "Open last saved version" and then delete the recovery data, and keep the recovery data on "Decide later".
C6: A-DOC-1 MUST recognise a project that is open in another running HackCAD and MUST NOT offer to recover it.
C7: A-DOC-1 MUST keep the recovery data and say why when neither the saved file it belongs to nor a recovery copy is there.
C8: A-UI-1 MUST offer "Discard" in the place of "Open last saved version" for a project that was never saved, and ask before it deletes the data.
V1: A process killed at a random moment loses no command that had been reported as done.
