---
id: R-TYPE-004
title: Main window with fixed regions
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 4
source: [F-TYPE-3.C1, F-TYPE-3.C2, SRC-16#p3, SRC-16#p4, SRC-16#p5, SRC-16#p10]
constrained_by: [A-UI-1]
design: [SCR-SHELL-02]
requires: [R-TYPE-003]
hash: 208d4e81508a
---

C1: A-UI-1 MUST show every project in one window with the twelve regions workspace tabs, project type chip, command search, context toolbar, model tree, library rail, viewport, view cube, properties panel, hint bar, history timeline and status bar, in the places the design gives.
C2: A-UI-1 MUST keep each region in the same place in every workspace and change only its contents.
C3: A-UI-1 MUST work from a window of 1280 × 800, and collapse the side panels to icon rails when the window is narrower than 1440 px.
C4: A-UI-1 MUST give every region and control a stable object name, so that acceptance scripts can find them.
C5: A-UI-1 MUST remember the window size and panel widths per member, and return a window to the visible area when a screen is no longer connected.
C6: A-UI-1 MUST show in a region whose tools are not built yet only its name and its empty text.
C7: A-UI-1 MUST stay responsive during core work: a click or key is acknowledged within 100 ms.
V1: The twelve regions are found by name in every workspace at the same position.
<!-- file: TC-1.md -->
---
id: TC-1
title: Same places everywhere
verifies: [C1, C2, C4, C6]
---

Qt Test, shell, 1600 × 1000.

**Given** a new project.
**When** each workspace is opened and the twelve regions are looked up by object name.
**Then** all twelve are found and visible in each workspace with identical rectangles, and each empty region shows its name or empty text.
<!-- file: TC-2.md -->
---
id: TC-2
title: Narrow window and memory
verifies: [C3, C5]
---

Qt Test, shell.

**Given** a window of 1600 × 1000 with the tree widened to 320 px.
**When** it is resized to 1300 × 800; then back; the app is restarted; and it is started once more with a stored position outside the screen.
**Then** at 1300 px both side panels are icon rails and the viewport is at least 900 px wide; an icon opens its panel over the viewport; after the restart the tree is 320 px wide; and the last window is fully visible.
<!-- file: TC-3.md -->
---
id: TC-3
title: Responsive during work
verifies: [C7]
---

Qt Test, shell, with a core job that takes 3 s.

**Given** the job running.
**When** a tab, a menu and a tree row are clicked.
**Then** each reacts within 100 ms.
<!-- file: prose.md -->
**Requirement.** A project has one window with twelve regions: workspace tabs, project type chip, command search, context toolbar, model tree, library rail, viewport, view cube, properties panel, hint bar, history timeline and status bar. What to do is on top, what exists is on the left, the model is in the middle, what is being changed is on the right, and what happened is along the bottom. The regions are in the same place in every workspace; only their contents change. The smallest window is 1280 × 800. Below 1440 px the side panels become icon rails that open over the view. Window size and panel widths are remembered per member, and a window is never left outside the visible screens. Every control has a fixed object name for the test scripts. The window answers a click or key within 0.1 seconds, even while geometry is being built (limit assumed).

In the first stage, regions are placeholders with their name and empty text. Later stages fill them.

**Rationale.** A window that never rearranges itself is the answer to members' complaint about workbench switching in FreeCAD (SRC-15#p2).

**Verification.** Qt Test on positions and sizes.
