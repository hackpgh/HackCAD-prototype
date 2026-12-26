---
id: R-TYPE-007
title: Change the type, add tool sets, show all tools
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 7
source: [F-TYPE-1.AC3, F-TYPE-1.AC4, F-TYPE-1.AC5, F-TYPE-1.C3, F-TYPE-1.C4, F-TYPE-1.C5, SRC-15#p4, SRC-18#p29]
constrained_by: [A-DOC-1, A-UI-1]
design: [SCR-SHELL-02.E2, SCR-SHELL-02.I4, DLG-SHELL-01]
requires: [R-TYPE-006, R-APP-002]
hash: b287d6fd2c02
pins: [specification@0.20.9]
---

C1: A-UI-1 MUST let the member change the project type and the tool sets at any time from the type chip and from Project ▸ Tool sets.
C2: A-DOC-1 MUST change only the type and tool-set fields when the type or sets change, as one undoable command; units, parameters, features and bodies stay as they are.
C3: A-UI-1 MUST apply the new toolbar, shelves and tabs at once, without reopening the project.
C4: A-UI-1 MUST show every registered tool, grouped by craft, while "Show all tools" is on, still marking those that cannot use the selection.
C5: A-UI-1 MUST keep everything made with a tool set when the set is turned off, and still open those features for editing.
V1: The document text before and after a change of type differs only in the type and tool-set fields.
<!-- file: TC-1.md -->
---
id: TC-1
title: Only two fields change
verifies: [C2]
---

GoogleTest, core.

**Given** a woodworking project in inches with three features.
**When** the type is changed to `print3d` and Motion is added; then Undo runs.
**Then** the document text differs from the original only in the type and tool-set fields, and is identical after Undo.
<!-- file: TC-2.md -->
---
id: TC-2
title: Applied at once
verifies: [C1, C3, C5]
---

Qt Test, shell.

**Given** a 3D print project with Motion on and one feature made with a Motion tool.
**When** the type is changed to Machining from the chip, and Motion is turned off in Project ▸ Tool sets.
**Then** the shelves are those of machining; the switcher and the Motion tools are gone; the project was not reopened; and double-clicking the feature opens its settings.
<!-- file: TC-3.md -->
---
id: TC-3
title: All tools
verifies: [C4]
---

Qt Test, shell.

**Given** a 3D print project with nothing selected.
**When** the chip is clicked and "Show all tools" chosen.
**Then** the number of tools shown equals the number registered, they are grouped by craft, and a tool that needs an edge is marked as not available with its reason.
<!-- file: prose.md -->
**Requirement.** The type and tool sets can be changed at any time from the type chip or Project ▸ Tool sets. Only those two fields of the project change, and the change can be undone. Units, parameters, features and bodies stay as they are, so a woodworking project switched to 3D print keeps its inches. The toolbar, shelves and tabs follow at once. "Show all tools" lists every tool, grouped by craft, and marks those that cannot use the current selection. Turning a tool set off hides its tools, but what was made with them stays and can still be edited.

Keeping the units on a change of type is assumed from "the model underneath is identical" (SRC-15#p4).

**Rationale.** Types are starting points, not walls (PT-1).

**Verification.** GoogleTest on the document, Qt Test on the shell.
