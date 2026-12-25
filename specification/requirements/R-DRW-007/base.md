---
id: R-DRW-007
title: Suggest a section for hidden depths
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 7
source: [F-DRW-2.C4, F-DRW-2.AC4]
constrained_by: [A-DRW-1, A-UI-1]
design: [SCR-DRAW-01.E5]
requires: [R-DRW-006]
hash: 78055d26f664
pins: [specification@0.12.6]
---

C1: A-DRW-1 MUST find a hidden depth when a pocket or blind hole of the drawn part has its floor visible in no view as a solid edge seen from the side, and no section passes through it.
C2: A-UI-1 MUST show one suggestion per sheet, "This part has hidden depths · Add a section", with a button that starts Section with a line through the largest such feature.
C3: A-UI-1 MUST NOT show the suggestion again on a sheet after the member dismisses it.
V1: The suggestion appears for a part with a blind pocket, not for a plain plate, and stays dismissed.
<!-- file: TC-1.md -->
---
id: TC-1
title: When to suggest
verifies: [C1]
---

GoogleTest.

**Given** a plain plate, a plate with a through hole, a plate with a blind pocket, and the last one with a section through the pocket,
**when** each sheet is checked,
**then** only the third has a hidden depth.
<!-- file: TC-2.md -->
---
id: TC-2
title: Accept and dismiss
verifies: [C2, C3]
---

Qt Test.

**Given** a sheet of the plate with the blind pocket,
**when** the test dismisses the hint and changes the model, and does the same on a second sheet but clicks the button,
**then** the first sheet shows no hint again, and the second has an active section line through the pocket's centre.
<!-- file: prose.md -->
**Requirement.** If a part has a pocket or a blind hole whose depth cannot be seen in any view, the hint bar says "This part has hidden depths · Add a section". The button starts a section through the largest such feature. The suggestion goes away when a section shows the depth, or when the member dismisses it; on that sheet it does not come back.

**Rationale.** New members may not think of a section (UF-36, SRC-20#p27). This is a Could: it can be left out without harm to other work.

**Verification.** GoogleTest for finding depths, Qt Test for the hint.
