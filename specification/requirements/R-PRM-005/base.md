---
id: R-PRM-005
title: The Parameters panel
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 5
source: [F-PRM-1.C3, F-PRM-1.C7, F-PRM-1.AC2]
constrained_by: [A-UI-1]
requires: [R-PRM-003, R-PRM-004]
design: [SCR-PARAM-01]
hash: dadeff789d24
pins: [specification@0.10.1]
---

C1: A-UI-1 MUST open the panel from Parameters on the toolbar, and from the command search.
C2: A-UI-1 MUST show for each parameter its name, its formula, its result with the unit, and the number of places that use it.
C3: A-UI-1 MUST add an empty row on + Add with the name field focused, and open the next empty row when Enter completes one.
C4: A-UI-1 MUST create a yes/no parameter when yes or no is typed as the value, and show it as a Yes / No switch.
C5: A-UI-1 MUST let the member make, name, reorder and remove groups, and drag parameters between them.
C6: A-UI-1 MUST apply an edit on Enter or when the field loses focus, and rebuild the model.
C7: A-UI-1 MUST show in red, with the reason, a row whose formula cannot be worked out.
C8: A-UI-1 MUST filter the rows by name while text is typed in the search field.
C9: A-UI-1 MUST show "No named values yet · Add your main sizes first, like width or wall" in an empty project.
C10: A-UI-1 MUST remove a group without removing its parameters, which move to the project's ungrouped ones.
V1: The ten Gridfinity values are typed with the keyboard alone, and the rows are read back.
<!-- file: TC-1.md -->
---
id: TC-1
title: Ten values by keyboard
verifies: [C1, C3, C4, C5]
---

Framework: Qt Test.

**Given** an empty project with the groups System and Bin.

**When** Parameters is clicked, and the ten Gridfinity names and values are typed with Tab and Enter only within each group.

**Then** the table has two and eight rows, and magnets is a switch that stands on Yes.
<!-- file: TC-2.md -->
---
id: TC-2
title: A formula row
verifies: [C2, C6]
---

Framework: Qt Test.

**Given** travel = 500 and rail_len = travel + 100, which an extrude uses.

**When** rail_len's row is read, and travel is set to 1000 by leaving the field.

**Then** the row reads rail_len, travel + 100, 600 mm, 1; then 1100 mm, and the extrude is 1100 long.
<!-- file: TC-3.md -->
---
id: TC-3
title: An error, and the search
verifies: [C7, C8]
---

Framework: Qt Test.

**Given** a table with thirty parameters.

**When** one formula is set to "wall +"; then "rail" is typed in the search field.

**Then** that row is red with "I don't understand this after 'wall +'"; then only names with "rail" in them are shown.
<!-- file: TC-4.md -->
---
id: TC-4
title: Empty, and removing a group
verifies: [C9, C10]
---

Framework: Qt Test.

**Given** an empty project, and the Gridfinity project.

**When** the panel opens in the first; the group System is removed in the second.

**Then** the first reads "No named values yet · Add your main sizes first, like width or wall"; in the second grid and unit_h still exist, ungrouped.
<!-- file: prose.md -->
**Requirement.** Parameters on the toolbar opens a table of all named values. Each row has the name, what was typed, the result with its unit, and how many places use it. + Add opens an empty row. Type a name, Tab, a value, Enter, and the next row is ready, so a list of sizes can be typed without the mouse.

Typing yes or no as a value makes a switch. Parameters can be put in named groups, such as System and Bin, and dragged between them. Removing a group keeps its parameters. A change takes effect on Enter or on leaving the field, and the model rebuilds. A row that cannot be worked out is red with the reason. The search field filters by name, and an empty table says how to start.

**Rationale.** Every tutorial starts here. SRC-25 and SRC-24 enter ten and fifteen values in one go, so speed at the keyboard matters more than decoration.

**Verification.** The ten Gridfinity values are typed with the keyboard alone, and the rows are read back.

- TC-1 (Qt Test): Ten values by keyboard.
- TC-2 (Qt Test): A formula row.
- TC-3 (Qt Test): An error, and the search.
- TC-4 (Qt Test): Empty, and removing a group.
