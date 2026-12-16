---
id: R-PRM-006
title: Type a name in any number field
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 6
source: [F-PRM-1.C1, F-PRM-1.C3, F-PRM-1.AC3]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-PRM-002, R-PRM-003]
design: [SCR-PARAM-02, DLG-PARAM-01, FL-PARAM-01, UXR-PARAM-001]
hash: d00eefa7bd41
pins: [specification@0.10.1]
---

C1: A-UI-1 MUST use one value field for every number in the application, which accepts numbers, units, formulas and parameter names, with or without a leading =.
C2: A-UI-1 MUST list the parameters that match the name being typed, with their values, those that begin with the typed letters first, and insert the chosen one on Tab, Enter or a click.
C3: A-UI-1 MUST show the result of a formula while it is being typed, and let the model preview it.
C4: A-UI-1 MUST ask "‹name› is new. Value?" under the field when Enter is pressed on a formula with an unknown name, with the field's former value filled in.
C5: A-DOC-1 MUST create the parameter in the project scope and set the field, as one undo step, when the value is given.
C6: A-UI-1 MUST ask for each unknown name in a formula that has several.
C7: A-DOC-1 MUST create nothing when the question is left with Esc.
C8: A-UI-1 MUST show under the field why a text is refused, and keep the text.
C9: A-UI-1 MUST return to the field, with its text kept, when the question is left with Esc.
V1: =r_corner is typed in a sketch dimension, an extrude distance and a pattern count; a new and a known name are used in each.
<!-- file: TC-1.md -->
---
id: TC-1
title: A new name in a dimension
verifies: [C4, C5]
---

Framework: Qt Test.

**Given** a rectangle whose width of 42 is being edited.

**When** =grid and Enter are typed, and then Enter again; then undo is pressed once.

**Then** the question reads "grid is new. Value?" with 42 filled in; grid = 42 exists and drives the width; after the undo there is no grid, and the width is a plain 42.
<!-- file: TC-2.md -->
---
id: TC-2
title: Suggestions
verifies: [C2]
---

Framework: Qt Test.

**Given** wall = 2, wall_top = 3, drywall = 12.

**When** "wa" is typed in an extrude distance, and ↓ and Tab are pressed.

**Then** the list is "wall 2 mm", "wall_top 3 mm", "drywall 12 mm", and the field reads wall_top.
<!-- file: TC-3.md -->
---
id: TC-3
title: The same field everywhere
verifies: [C1, C3]
---

Framework: Qt Test.

**Given** wall = 2 and n = 4.

**When** =wall * 2 is typed in a sketch dimension, an extrude distance, a fillet radius and a pattern spacing, and n in a pattern count.

**Then** each shows "= 4 mm" while typing and accepts it, and the count is 4.
<!-- file: TC-4.md -->
---
id: TC-4
title: Two new names, and Esc
verifies: [C6, C7, C9]
---

Framework: Qt Test.

**Given** an extrude distance of 10.

**When** =base_h + lip_h and Enter are typed, and 8 is given; the second question is left with Esc.

**Then** two questions were asked, no parameter exists, and the field still reads =base_h + lip_h.
<!-- file: TC-5.md -->
---
id: TC-5
title: Refused text stays
verifies: [C8]
---

Framework: Qt Test.

**Given** a length field.

**When** "12 +" and Enter are typed.

**Then** the field keeps "12 +" with the reason under it, and the value in force is the former one.
<!-- file: prose.md -->
**Requirement.** Every number field is the same field: a sketch size, an extrude distance, a fillet radius, a pattern count. Type a number, a number with a unit, or a formula; a = in front is allowed but not needed. While a name is typed, matching parameters appear with their values, those that begin with the typed letters first, and Tab, Enter or a click puts one in. The result shows as you type, and the model previews it.

If the name does not exist yet, pressing Enter asks "r_corner is new. Value?" with the field's former value filled in. Give a value, and the parameter is created in the project and drives the field, as one undo step. Several new names are asked for one by one. Esc creates nothing. Text that is refused stays in the field with the reason below it.

**Rationale.** SRC-18 calls this "naming as you go". Asking for the value right there keeps the member in the sketch instead of sending them to another panel.

**Verification.** =r_corner is typed in a sketch dimension, an extrude distance and a pattern count; a new and a known name are used in each.

- TC-1 (Qt Test): A new name in a dimension.
- TC-2 (Qt Test): Suggestions.
- TC-3 (Qt Test): The same field everywhere.
- TC-4 (Qt Test): Two new names, and Esc.
- TC-5 (Qt Test): Refused text stays.
