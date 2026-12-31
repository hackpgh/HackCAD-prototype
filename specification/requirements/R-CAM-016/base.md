---
id: R-CAM-016
title: Operation names explain themselves
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 16
source: [F-CAM-2.C4]
constrained_by: [A-UI-1, A-HELP-1]
design: [SCR-CAM-02.E1, UXR-CAM-002.C1, UXR-CAM-002.C2, UXR-CAM-002.V1]
requires: [R-CAM-009]
hash: c8d9cc93d4dc
pins: [specification@0.21.4]
---

C1: A-HELP-1 MUST hold one sentence of at most 90 characters for each of: Face, Pocket, Contour, Drill, Peck drill, Spot, Bore, Tap, Countersink, Engrave, V-carve, Relief rough, Relief finish, Isolation and Outline.
C2: A-UI-1 MUST show that sentence under the name in the operation panel and, on hover or keyboard focus, in the toolbar.
C3: A-HELP-1 MUST keep the sentences in the translatable strings.
C4: A-HELP-1 MUST have one for every operation type.
V1: A member can read what Bore means without leaving the panel.
<!-- file: TC-1.md -->
---
id: TC-1
title: No type without a sentence
verifies: [C1, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** the list of operation types.

**When** each is looked up in the strings.

**Then** every one has a sentence of at most 90 characters, and a made-up type in the test fails the check.
<!-- file: TC-2.md -->
---
id: TC-2
title: Bore
verifies: [C2]
---

**Runner.** Qt Test (shell)

**Given** a job with a bore operation.

**When** its panel is opened, and then Bore is focused in the toolbar by keyboard.

**Then** both show the same sentence.
<!-- file: prose.md -->
**Requirement.** Every operation has a plain name and one sentence that says what it does.

- The help engine must hold one sentence of at most 90 characters for each of: Face, Pocket, Contour, Drill, Peck drill, Spot, Bore, Tap, Countersink, Engrave, V-carve, Relief rough, Relief finish, Isolation and Outline.
- The app window must show that sentence under the name in the operation panel and, on hover or keyboard focus, in the toolbar.
- The help engine must keep the sentences in the translatable strings, and must have one for every operation type.

**Rationale.** Bore, tap and helical are machining terms (UF-45, SRC-22#p22). The length limit is assumed, to fit one line.

**Verification.** GoogleTest goes through the operation types; Qt Test reads the panel and the toolbar. A member can read what Bore means without leaving the panel.
