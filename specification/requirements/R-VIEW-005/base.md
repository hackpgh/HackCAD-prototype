---
id: R-VIEW-005
title: Status block
status: active
version: 0.2.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 5
source: [F-VIEW-5.AC1, F-VIEW-5.AC2, F-VIEW-5.AC3, F-VIEW-5.C1, F-VIEW-5.C2, F-VIEW-5.C3, SRC-15#p33, SRC-16#p7, SRC-28#p20]
constrained_by: [A-UI-1]
design: [SCR-SHELL-08, UXR-SHELL-007, FL-SHELL-05]
requires: [R-VIEW-001, R-TYPE-009]
hash: 991e67b5fec6
pins: [specification@0.12.6]
---

C1: A-UI-1 MUST show a pill in the viewport's lower-right corner with one count per kind of item reported, such as "2 REF · 2 free", leaving out counts of zero.
C2: A-UI-1 MUST NOT show the block when there is nothing to report.
C3: A-UI-1 MUST expand or collapse it with a click on the pill and with B, and collapse it when the pointer leaves it or the active tool changes.
C4: A-UI-1 MUST list, when expanded, each reference with its source and linked state and the actions show or hide, "Copy into sketch" and remove; the free parts; and whether parts are see-through.
C5: A-UI-1 MUST keep hiding separate from removing: a hidden reference stays in the list and in the count.
C6: A-UI-1 MUST open a project with the block in the state, expanded or collapsed, that the member last chose with a click or B.
C7: A-UI-1 MUST let other parts of the app register a count and a list section.
V1: Two references and two free parts read "2 REF · 2 free".
<!-- file: TC-1.md -->
---
id: TC-1
title: Counts
verifies: [C1, C2, C7]
---

Qt Test, shell.

**Given** a sketch with no references, and then two references and a test source reporting 2 "free" and 0 "unmade".
**When** the viewport is read before and after.
**Then** there is no pill at first, and then one in the lower-right corner reading "2 REF · 2 free".
<!-- file: TC-2.md -->
---
id: TC-2
title: Open, act, close
verifies: [C3, C4, C5]
---

Qt Test, shell.

**Given** the two references "Case openings" (linked) and "Logo", and an open sketch.
**When** B is pressed, "Case openings" is hidden with its eye button, "Logo" is copied into the sketch and then removed, and the pointer leaves the block.
**Then** the list showed both with their source; the hidden one is no longer drawn and the pill reads "1 REF · 2 free"; the sketch has Logo's lines; and the block is collapsed at the end.
<!-- file: TC-3.md -->
---
id: TC-3
title: Remembered per member
verifies: [C6]
---

Qt Test, shell.

**Given** Ana, who opened the block with B, let it close by moving away, and closed the project.
**When** Ana and then Ben open the project.
**Then** it starts expanded for Ana and collapsed for Ben.
<!-- file: prose.md -->
**Requirement.** A small pill in the lower-right corner of the view counts what is special about it, such as "2 REF · 2 free". Zero counts are left out, and with nothing to report there is no pill. A click or B opens it. It then lists each reference with its source and whether it is linked, with buttons to show or hide it, copy it into the open sketch or remove it; then the free parts; and whether parts in front are see-through. Hiding is not removing: a hidden reference still counts. The block closes when the pointer leaves it or another tool starts. When a project is opened, it starts in the state the member last chose. Other parts of the app can add their own line, such as unmade connections on a board.

In stage S6 only references are reported. Free parts and see-through come with assemblies.

**Rationale.** Overlays had no home, and members lost track of them (UF-112).

**Verification.** Qt Test with test entries.
