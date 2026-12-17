---
id: R-APP-002
title: Undo and redo without a limit
status: active
version: 0.4.5
rev: 2
page: REQ.APP
slot: reqs
order: 2
source: [F-APP-2.AC1, F-APP-2.C1, F-APP-2.C2]
constrained_by: [A-DOC-1, A-UI-1]
design: [SCR-SHELL-02.I6, SCR-SHELL-02.I3, FL-SHELL-01]
requires: [R-APP-001]
hash: 28f6d75eb1b7
refs: [A-DOC-1, A-UI-1]
pins: [specification@0.10.15]
---

C1: A-DOC-1 MUST be able to undo every committed command since the document was opened, in reverse order, with no fixed limit.
C2: A-DOC-1 MUST restore exactly the earlier document on undo and exactly the later one on redo.
C3: A-DOC-1 MUST clear the redo list when a new command is committed after an undo.
C4: A-DOC-1 MUST treat commands that follow each other with the same `group`, such as one drag, as a single undo step; another command, an undo or a redo ends the group.
C5: A-DOC-1 MUST keep the undo and redo lists unchanged by an autosave, a save or a change of workspace.
C6: A-UI-1 MUST bind undo to Ctrl/Cmd+Z and redo to Shift+Ctrl/Cmd+Z in every workspace, name the step in the Edit menu ("Undo Fillet 2"), and disable each command when there is nothing to undo or redo.
C7: A-UI-1 MUST name a step that adds a feature by the feature's name alone, and any other step by "Create", "Edit", "Rename" or "Delete" and the name of what it worked on.
V1: After any number of undos the document text equals the text recorded at that point.
