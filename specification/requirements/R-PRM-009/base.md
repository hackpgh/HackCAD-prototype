---
id: R-PRM-009
title: Project and part scopes
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 9
source: [F-PRM-2.C1, F-PRM-2.C2, F-PRM-2.AC1]
constrained_by: [A-DOC-1, A-PRM-1, A-UI-1]
requires: [R-PRM-003]
design: [SCR-PARAM-01.E4, SCR-PARAM-01.S4]
hash: fe90eef82cea
pins: [specification@0.5.0]
---

C1: A-PRM-1 MUST keep each parameter in one of the scopes project, part, printer, material or template.
C2: A-PRM-1 MUST look a plain name up in the part that holds the formula first, and then in the project.
C3: A-PRM-1 MUST let a part use names that the project or another part uses as well, each with its own value.
C4: A-PRM-1 MUST NOT let a project parameter, or one part, use another part's parameters, and name the part that has the name in the refusal.
C5: A-DOC-1 MUST create new parameters in the project scope unless a part is chosen.
C6: A-DOC-1 MUST move a parameter between the project and a part on request, when no use loses its value by it, and otherwise name the uses that would.
C7: A-UI-1 MUST list the project scope first, then one heading per part that has parameters of its own, then Printer, Material and Library parts.
C8: A-UI-1 MUST show on a part's parameter that it is used instead of the project's value of the same name.
V1: Two parts and the project each define boss_h; each formula's result is read.
<!-- file: TC-1.md -->
---
id: TC-1
title: The same name in two parts
verifies: [C1, C2, C3]
---

Framework: GoogleTest.

**Given** boss_h = 10 in the project, 8 in Back and 12 in Front, and a formula boss_h + 1 in Back, Front, and a third part Lid.

**When** the formulas are evaluated.

**Then** the results are 9, 13 and 11.
<!-- file: TC-2.md -->
---
id: TC-2
title: Not across parts
verifies: [C4]
---

Framework: GoogleTest.

**Given** rib_t = 2 in Back only.

**When** rib_t is used in Front, and in a project parameter.

**Then** both are refused with "rib_t belongs to the part Back. Move it to the project to use it here."
<!-- file: TC-3.md -->
---
id: TC-3
title: Moving
verifies: [C5, C6]
---

Framework: GoogleTest.

**Given** wall in the project, used in Back and Front, and rib_t in Back.

**When** wall is moved to Back; rib_t is moved to the project; a new parameter is created without a choice of part.

**Then** the first is refused and names the use in Front; the second succeeds without a change of value; the new one is in the project.
<!-- file: TC-4.md -->
---
id: TC-4
title: The panel's order
verifies: [C7, C8]
---

Framework: Qt Test.

**Given** the project of the first test with a printer chosen.

**When** the panel is opened.

**Then** the headings are Project, Back, Front, Printer; Back's row reads "Used in Back instead of the project's 10 mm".
<!-- file: prose.md -->
**Requirement.** Most parameters belong to the project and can be used everywhere. A part can also have its own. The same name can therefore mean 8 in the back shell and 12 in the front shell. Inside a part, its own value comes first and the project's second. One part cannot read another's values, nor can the project; the message then says which part has the name.

New parameters go to the project unless a part is chosen. A parameter can be moved between the two when nothing that uses it would be left without a value. In the panel the project comes first, then each part with its own values, then the printer, the material and the library parts. A part's value that hides a project value says so.

**Rationale.** SRC-18's example is boss_h "in the back shell". Keeping one part from reading another avoids hidden ties; a value that two parts need belongs to the project.

**Verification.** Two parts and the project each define boss_h; each formula's result is read.

- TC-1 (GoogleTest): The same name in two parts.
- TC-2 (GoogleTest): Not across parts.
- TC-3 (GoogleTest): Moving.
- TC-4 (Qt Test): The panel's order.
