---
id: R-PRM-011
title: Copy a set of parameters between projects
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 11
source: [F-PRM-2.C5, F-PRM-2.AC4]
constrained_by: [A-DOC-1, A-PRM-1, A-UI-1]
requires: [R-PRM-009]
design: [DLG-PARAM-03, SCR-PARAM-01.E5]
hash: 2e272bf9683d
pins: [specification@0.5.0]
---

C1: A-UI-1 MUST copy a group, or the selected parameters, with Copy set, and add them to another project with Paste set.
C2: A-PRM-1 MUST write the set as text that holds the set's name and each parameter's name, formula, kind and unit.
C3: A-PRM-1 MUST add for a copied formula the parameters it uses that are in neither the set nor the target, as plain values, and name them before they are added.
C4: A-UI-1 MUST ask for each name that exists in the target with another value: Keep mine, which is preselected, Use theirs, or Add as a new name, with _2 suggested.
C5: A-PRM-1 MUST use a new name in the formulas of the set as well.
C6: A-DOC-1 MUST add the set in a group named after it, as one undo step, with no link to the source project.
C7: A-PRM-1 MUST refuse text that is not a parameter set, and change nothing.
V1: A set with a formula, a missing name and a clash is pasted, and the target's values are read.
<!-- file: TC-1.md -->
---
id: TC-1
title: The Gridfinity set
verifies: [C1, C2, C6]
---

Framework: GoogleTest.

**Given** project A with the group Gridfinity (grid = 42, height_unit = 7), and an empty project B.

**When** the set is copied from A and pasted in B; then grid becomes 50 in A.

**Then** B has the group Gridfinity with 42 and 7, also after the change; one undo in B removes both.
<!-- file: TC-2.md -->
---
id: TC-2
title: A missing name
verifies: [C3]
---

Framework: GoogleTest.

**Given** a set with inner = grid - 2 * wall, where wall = 1.2 is not in the set.

**When** it is pasted in an empty project.

**Then** the list names wall as added with the value 1.2, and inner is 39.6.
<!-- file: TC-3.md -->
---
id: TC-3
title: A clash
verifies: [C4, C5]
---

Framework: Qt Test.

**Given** a target with grid = 25, and the set grid = 42, cell = grid * 2.

**When** it is pasted three times from the start, once with each choice.

**Then** Keep mine gives grid 25 and cell 50; Use theirs gives 42 and 84; Add as a new name gives grid 25, grid_2 42, and cell = grid_2 * 2 = 84. Keep mine was preselected.
<!-- file: TC-4.md -->
---
id: TC-4
title: Something else on the clipboard
verifies: [C7]
---

Framework: GoogleTest.

**Given** the text "hello" and a cut-off set.

**When** each is pasted.

**Then** both are refused with "This isn't a set of parameters", and the project's hash is unchanged.
<!-- file: prose.md -->
**Requirement.** Choose Copy set on a group, or on selected parameters, open another project and choose Paste set. The parameters arrive in a group with the same name. From then on the projects are independent.

Before anything is added, a list shows what will come. If a name exists already with another value, choose Keep mine (preselected), Use theirs, or Add as a new name. If a formula in the set uses something that is in neither place, that is added as a plain value, and the list says so. Pasting is one undo step.

The set is text, so it can also be sent in a message. Anything else on the clipboard is refused.

**Rationale.** PM-6. The example is a Gridfinity set with grid = 42 and height_unit = 7. Keep mine is preselected because it cannot change the project that is open. That the set travels as text, and the three choices, are assumed.

**Verification.** A set with a formula, a missing name and a clash is pasted, and the target's values are read.

- TC-1 (GoogleTest): The Gridfinity set.
- TC-2 (GoogleTest): A missing name.
- TC-3 (Qt Test): A clash.
- TC-4 (GoogleTest): Something else on the clipboard.
