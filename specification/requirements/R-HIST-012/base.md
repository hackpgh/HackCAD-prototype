---
id: R-HIST-012
title: Enlarge a step and compare it side by side
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 12
requires: [R-HIST-011, R-HIST-008]
source: [F-HIST-3.AC3, F-HIST-3.AC4]
constrained_by: [A-UI-1, A-REND-1, A-EVAL-1]
design: [SCR-MODEL-02.E6, SCR-MODEL-02.I2, SCR-MODEL-02.I6, SCR-MODEL-03]
hash: b9f1e6aff9d9
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST show an enlarged picture in the viewport's lower-right corner after a step has been hovered for 500 ms, and remove it when the pointer leaves the step and the picture.
C2: A-UI-1 MUST NOT change the rollback position or the document by hovering or by Split view.
C3: A-UI-1 MUST open Split view with V for the hovered or selected step, with that step on the left and the finished part on the right, and close it with V.
C4: A-REND-1 MUST draw both panes from cached shapes, with the step's change in orange on the left.
C5: A-UI-1 MUST move both cameras together while they are linked, which is the default, and separately after "Cameras linked" is clicked.
C6: A-UI-1 MUST allow orbit, pan, zoom, section and measure in both panes, and no editing in the left one.
C7: A-UI-1 MUST change only the left pane when another step is clicked while Split view is open.
C8: A-UI-1 MUST open the step that made a face when that face is clicked in the left pane.
V1: The document revision is the same before and after a session with hover and Split view.
<!-- file: TC-1.md -->
---
id: TC-1
title: Hover
verifies: [C1, C2]
---

Qt Test.

**Given** a seven-step part at the end of its history.

**When** step 2 is hovered for 600 ms, then the pointer leaves.

**Then** the preview appears after 500 ms (± 100 ms), shows step 2, and disappears; rollback position and revision are unchanged.
<!-- file: TC-2.md -->
---
id: TC-2
title: Split view
verifies: [C3, C4, C5, C7]
---

Qt Test.

**Given** the same part.

**When** step 4 is selected and V pressed; the right pane is turned by 30°; step 5 is clicked; the cameras are unlinked and the right pane turned again; V is pressed.

**Then** the left pane shows step 4 with orange faces and turns by 30° too; then it shows step 5; after unlinking it stays still; at the end there is one view and the history is not rolled back.
<!-- file: TC-3.md -->
---
id: TC-3
title: The left pane is for looking
verifies: [C6, C8]
---

Qt Test.

**Given** Split view at Shell 1.

**When** the distance between two faces is measured on the left, a drag on a face of the left pane is tried, and a wall face is clicked.

**Then** the measured value equals the wall; the drag turns or does nothing but makes no step; the click opens Shell 1 with the banner "Editing step 4 of 7 · Shell 1".
<!-- file: prose.md -->
**Requirement.** Hovering a step for half a second shows its picture enlarged in the lower-right corner of the viewport; the model does not move. V opens Split view: the chosen step on the left with its change in orange, the finished part on the right. Both can be turned, moved, zoomed, cut and measured. Their cameras move together until "Cameras linked" is clicked. While Split view is open, a click on another step changes the left side only and does not roll the history back. The left side cannot be edited; clicking a face there opens the step that made it through the normal editing banner. V, or "Close split (V)", returns to one view. Nothing in this requirement changes the document.

**Rationale.** Comparing needs both states at once, and there must be only one way to change history (SRC-28#p6, SRC-16#p28). The half second matches the hover time of the tool pictures (SRC-16#p8).

**Verification.** Scripts in the app, with the document revision checked before and after.
