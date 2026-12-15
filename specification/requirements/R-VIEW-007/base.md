---
id: R-VIEW-007
title: Display modes
status: active
version: 0.2.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 7
source: [F-VIEW-2.AC1, F-VIEW-2.AC2, F-VIEW-2.AC3, F-VIEW-2.C1, F-VIEW-2.C2, SRC-15#p18]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-06.E3, SCR-SHELL-06.I6]
requires: [R-VIEW-003]
hash: af244a892889
pins: [specification@0.5.0]
---

C1: A-REND-1 MUST offer the modes shaded, shaded with edges, wireframe and x-ray, with shaded with edges as the default.
C2: A-REND-1 MUST draw in x-ray all faces at 30 % opacity with all edges visible, and in wireframe all edges and no faces.
C3: A-UI-1 MUST let items behind others be highlighted and selected in x-ray and wireframe, and cycle through items under the pointer with repeated clicks.
C4: A-UI-1 MUST show the current mode's name, and keep the mode per workspace while the project is open.
C5: A-UI-1 MUST NOT change the document, the selection or an export when the mode changes.
V1: A bearing in a closed housing can be picked in x-ray and not in shaded mode.
<!-- file: TC-1.md -->
---
id: TC-1
title: Four looks
verifies: [C1, C2, C4]
---

Qt Test, shell.

**Given** a closed housing with a bearing inside, isometric view.
**When** each mode is chosen from the menu and captured; then Drawing is opened and Model again.
**Then** a new project starts in "Shaded with edges"; the housing hides the bearing in the two shaded modes and not in the other two; wireframe has no filled pixels; the button names the mode each time; and the mode is kept on return.
<!-- file: TC-2.md -->
---
id: TC-2
title: Picking through
verifies: [C3, C5]
---

Qt Test, shell.

**Given** the same model with nothing selected.
**When** the centre is clicked in shaded mode, and three times in x-ray; then the mode changes to shaded and an STL is exported.
**Then** the first click selects the housing's face; the x-ray clicks select the housing, then a face of the bearing, then the one behind it; the selection survives the change of mode; and the STL equals one exported in x-ray.
<!-- file: prose.md -->
**Requirement.** The model can be shown shaded, shaded with edges (the default, assumed), as a wireframe or as an x-ray. X-ray draws all faces at 30 % opacity (assumed) with every edge visible; wireframe draws only edges. In both, hidden items can be picked, and clicking again at the same place moves on to the next item behind. The current mode is always named. Each workspace keeps its own mode while the project is open. Modes never change the model, the selection or an export.

**Rationale.** Assemblies hide their most important parts; the modes are a Must (VW-3).

**Verification.** Image checks and picking tests.
