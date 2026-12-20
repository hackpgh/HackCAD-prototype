---
id: R-PRM-013
title: The Condition row and the greyed step
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 13
source: [F-PRM-4.C2, F-PRM-4.C3, F-PRM-4.AC2]
constrained_by: [A-UI-1]
requires: [R-PRM-012]
design: [SCR-PARAM-04]
hash: 4c2272f0631d
pins: [specification@0.12.6]
---

C1: A-UI-1 MUST show a Condition row as the last row of every feature's panel, which offers Always, each yes/no parameter with = yes and = no, and New yes/no parameter.
C2: A-UI-1 MUST open the panel at this row from Only when on a feature's right-click menu.
C3: A-UI-1 MUST preview the model when another condition is picked, before the panel is accepted.
C4: A-UI-1 MUST show a feature whose condition is not met in grey in the history and in the model tree, and keep it in its place.
C5: A-UI-1 MUST show "Off: only when magnets = yes", with the feature's own condition, when the greyed step is hovered.
C6: A-UI-1 MUST let the settings of a feature that is off be edited, with "Off at the moment" beside the row.
C7: A-UI-1 MUST distinguish a step that is off by its condition from one that is suppressed by hand, in the hover text.
V1: Every registered feature type's panel is opened and checked for the row.
<!-- file: TC-1.md -->
---
id: TC-1
title: On every panel
verifies: [C1]
---

Framework: Qt Test.

**Given** one feature of each registered type, and the yes/no parameters magnets and lid.

**When** each panel is opened.

**Then** its last row is Condition on Always, and the choices are Always, magnets = yes, magnets = no, lid = yes, lid = no and New yes/no parameter.
<!-- file: TC-2.md -->
---
id: TC-2
title: SRC-25, step 11
verifies: [C2, C3, C4, C5]
---

Framework: Qt Test.

**Given** the bin with its magnet pattern.

**When** Only when is chosen on the pattern and magnets = no is picked, and then magnets = yes; OK; magnets is set to no in the Parameters panel; the step is hovered.

**Then** the preview loses the holes and gets them back; afterwards the step is grey in its place, and the hover text is "Off: only when magnets = yes".
<!-- file: TC-3.md -->
---
id: TC-3
title: Edit while off
verifies: [C6, C7]
---

Framework: Qt Test.

**Given** the greyed pattern, and a fillet suppressed by hand.

**When** the pattern's panel is opened and its spacing changed; the fillet is hovered.

**Then** the panel shows "Off at the moment" and keeps the new spacing; the fillet's hover text is "Suppressed".
<!-- file: prose.md -->
**Requirement.** The last row in every feature's panel is Condition. It reads Always until something else is chosen: magnets = yes, magnets = no, and so on for each yes/no parameter, or New yes/no parameter. Right-click a feature and choose Only when to go straight to it. The model previews the choice.

A feature that is off stays in its place in the history and the tree, in grey. Hovering it says "Off: only when magnets = yes", and one that was suppressed by hand says that instead. A feature can be edited while it is off; the panel then says "Off at the moment".

**Rationale.** UF-68 asks for the same row on every feature, and for the condition on hover, because members wondered where a hidden feature had gone.

**Verification.** Every registered feature type's panel is opened and checked for the row.

- TC-1 (Qt Test): On every panel.
- TC-2 (Qt Test): SRC-25, step 11.
- TC-3 (Qt Test): Edit while off.
