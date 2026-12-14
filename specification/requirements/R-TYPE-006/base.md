---
id: R-TYPE-006
title: "Toolbar: tool sets and selection"
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 6
source: [F-TYPE-3.AC2, F-TYPE-3.AC4, F-TYPE-3.C3, F-TYPE-3.C4, SRC-15#p23, SRC-15#p35, SRC-16#p4, SRC-16#p6, SRC-16#p33]
constrained_by: [A-UI-1, A-PROF-1]
design: [SCR-SHELL-05.E1, SCR-SHELL-05.E2, SCR-SHELL-05.S1, SCR-SHELL-05.S4, SCR-SHELL-05.I2, SCR-SHELL-05.I3]
requires: [R-TYPE-004, R-TYPE-001]
hash: 0ce53488acd9
---

C1: A-UI-1 MUST show, at the left of the Model toolbar, a switcher with "Model" and one segment per tool set that is on, and no switcher when none is on.
C2: A-UI-1 MUST change the toolbar group and the library shelves when a segment is chosen, and MUST NOT change the workspace tab.
C3: A-UI-1 MUST show only the tools of the current set that can use the current selection, in the order of the type profile.
C4: A-UI-1 MUST show the type's starting tools when nothing is selected.
C5: A-UI-1 MUST take each tool's rule for usable selections from one tool register that also serves menus, command search and hints.
C6: A-UI-1 MUST keep an active tool visible and highlighted until it ends, whatever is selected.
C7: A-UI-1 MUST move groups that do not fit into a "More ▾" menu.
V1: With a flat face selected, the toolbar offers Sketch, Push-pull, Fillet and Hole.
<!-- file: TC-1.md -->
---
id: TC-1
title: Switcher
verifies: [C1, C2]
---

Qt Test, shell (SRC-27#p2, step 1).

**Given** the project `cam-slider` with Motion and Electronics, and another with no sets.
**When** "Electronics" is clicked in the switcher, and then "Model".
**Then** the first project shows "Model · Motion · Electronics"; the tools and shelves change to the Electronics ones and back; the Model tab stays current; and the second project has no switcher.
<!-- file: TC-2.md -->
---
id: TC-2
title: Only what applies
verifies: [C3, C4, C5]
---

Qt Test, shell.

**Given** a 3D print project with a box, and a test tool registered for edges only.
**When** nothing, then the top face, then an edge is selected.
**Then** the starting tools show first; the face shows Sketch, Push-pull, Fillet and Hole, not the test tool; the edge shows Fillet and the test tool, not Sketch; and command search gives the test tool the line "Select an edge first" while the face is selected.
<!-- file: TC-3.md -->
---
id: TC-3
title: Active tool and narrow bar
verifies: [C6, C7]
---

Qt Test, shell.

**Given** Extrude active on a face.
**When** the selection changes to an edge, and then the window is narrowed to 1280 px.
**Then** Extrude stays highlighted and visible, and tools that do not fit are listed under "More ▾" in the same order.
<!-- file: prose.md -->
**Requirement.** When a project uses tool sets, a switcher at the left of the Model toolbar shows "Model" and each set, with the current one filled. Choosing a set changes the tools and the library shelves, never the workspace tab. The toolbar offers only tools that can use what is selected, in the order the project type gives; with nothing selected it shows the type's starting tools. A flat face, for example, offers Sketch, Push-pull, Fillet and Hole. A tool in use stays visible until it ends. Tools that do not fit go into a "More ▾" menu. Every tool declares once what it can work on, and the toolbar, menus, command search and hints all use that declaration.

**Rationale.** The camera slider review found that members lost their way when the toolbar changed with no visible control (UF-11).

**Verification.** Qt Test with the shipped tools and a test tool.
