---
id: R-APP-915
title: Screens match their mockups
status: active
version: 0.4.1
rev: 1
page: REQ.APP
slot: reqs
order: 915
source: [F-APP-5, SRC-33]
constrained_by: [A-UI-1, A-TEST-1]
design: [UXR-GEN-001]
requires: [R-APP-026]
hash: 1f794bb1b74f
refs: [A-TEST-1, A-UI-1, SCR-SHELL-02, UXR-GEN-001]
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST use Qt's Fusion style on every system, with a light and a dark palette, and follow the system when it changes between the two.
C2: A-UI-1 MUST build each screen and dialog with the elements, wording, kinds of control, order, grouping and placement of its mockup, as UXR-GEN-001 says.
C3: A-UI-1 MUST give the control or container of each E clause it builds the object name `<screen>.E<n>`, such as `SCR-SHELL-02.E1`.
C4: A-TEST-1 MUST check, for each built screen, that every E clause listed as built has a control with that object name, and that its fixed wording is the wording of the clause.
C5: A-TEST-1 MUST save a window picture of each built screen in the state of its mockup, 1440 × 900 at scale 1 for a window and at natural size for a dialog, in the light theme, and offer it as a download of the CI run.
C6: The check MUST list the E clauses of a screen that are not built yet, and MUST NOT fail for them.
C7: The check MUST treat each text in quotation marks in an E clause as fixed wording, except those that the list of built clauses names as exceptions with a reason, and MUST report each exception.
C8: The check MUST fail for an E clause that is listed as built but missing from the mockup until the list names the state in which it exists; it MUST then look for it in that state, and fail when the test does not open that state.
C9: The check MUST fail for a control that carries the name of an E clause not listed as built.
C10: The E clauses of the listed screens MUST be in the code repository as a copy made by a script, and a test MUST fail when the copy differs from the design, or be skipped where the design is not at hand.
V1: Renaming a button or removing an element that is listed as built fails the check and names the screen and the clause.
