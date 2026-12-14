---
id: R-APP-011
title: Save, close and the status bar
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 11
source: [F-APP-2.C3, F-APP-1.C1, SRC-16#p5, SRC-16#p13]
constrained_by: [A-UI-1]
design: [SCR-SHELL-04, SCR-SHELL-02.S6, SCR-SHELL-02.S7, UC-SHELL-10]
requires: [R-APP-005, R-APP-009]
hash: f2dc3a3dc799
---

C1: A-UI-1 MUST show in the status bar, at all times, the save state ("Saved", "Unsaved changes" or "Saving…") and the units with their precision.
C2: A-UI-1 MUST show a summary of the selection: the number and kind of items, with the area of faces and the length of edges.
C3: A-UI-1 MUST save with Ctrl/Cmd+S, and ask for a place, suggesting the project name, only when the project has no file yet.
C4: A-UI-1 MUST ask "Save changes to ‹name›?" with "Save", "Don't save" and "Cancel" when a project with unsaved changes is closed, and keep it open on "Cancel" or when saving fails.
C5: A-UI-1 MUST offer "Save as…" when the project file is read-only or locked.
C6: A-UI-1 MUST let each workspace put one message in the status bar's message area, and show the duration of the last rebuild there for 5 s after it ends.
V1: The save state is right after a change, a save, and an undo back to the saved state.
