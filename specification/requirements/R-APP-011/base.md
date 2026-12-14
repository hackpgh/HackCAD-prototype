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
<!-- file: TC-1.md -->
---
id: TC-1
title: Save state and selection
verifies: [C1, C2, C3]
---

Qt Test, shell.

**Given** a new 3D print project "cube" with a 40 × 40 × 10 mm extrude.
**When** Ctrl/Cmd+S is pressed and the suggested name accepted; the distance is changed to 12; Undo is pressed; the top face is clicked; then two bodies are selected.
**Then** the dialog suggests `cube.hackcad`; the state reads "Saved", "Unsaved changes", then "Saved"; the units read "mm · 0.01"; the summary reads "1 face · 1,600 mm²" and then "2 bodies".
<!-- file: TC-2.md -->
---
id: TC-2
title: Closing with changes
verifies: [C4]
---

Qt Test, shell.

**Given** a project with unsaved changes and a file layer that refuses to write.
**When** the window is closed and "Cancel" is chosen; then closed again and "Save" chosen; then, with writing allowed, closed and "Don't save" chosen.
**Then** the project stays open after the first two, the second with a message naming the reason; it closes after the third and the file is unchanged.
<!-- file: TC-3.md -->
---
id: TC-3
title: Read-only file and messages
verifies: [C5, C6]
---

Qt Test, shell, simulated clock.

**Given** a project opened from a read-only file.
**When** Ctrl/Cmd+S is pressed; then a rebuild of 400 ms ends while the workspace's message is "2 things free: height, position".
**Then** a "Save as…" dialog opens; the message area shows "Rebuilt in 0.4 s" for 5 s and then the workspace's message again.
<!-- file: prose.md -->
**Requirement.** The status bar always shows whether the project is saved and which units and precision it uses. It sums up the selection, such as "1 face · 1,600 mm²". It also has room for one message from the active workspace and shows how long the last rebuild took, for 5 seconds (assumed). Ctrl/Cmd+S saves; a new project asks for a place once and suggests its name. Closing with unsaved changes asks "Save changes to ‹name›?" with Save, Don't save and Cancel. Cancel, or a failed save, keeps the project open. A read-only or locked file offers "Save as…".

Undoing back to the saved state counts as saved, so the app does not ask needlessly.

**Rationale.** Members should never wonder whether their work is safe.

**Verification.** Qt Test on the real window.
