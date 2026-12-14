---
id: R-APP-915
title: Screens match their mockups
status: active
version: 0.4.0
rev: 0
page: REQ.APP
slot: reqs
order: 915
source: [F-APP-5, SRC-33]
constrained_by: [A-UI-1, A-TEST-1]
design: [UXR-GEN-001]
requires: [R-APP-026]
hash: 322e65dc29e3
---

C1: A-UI-1 MUST use Qt's Fusion style on every system, with a light and a dark palette.
C2: A-UI-1 MUST build each screen and dialog with the elements, wording, kinds of control, order, grouping and placement of its mockup, as UXR-GEN-001 says.
C3: A-UI-1 MUST give the control or container of each E clause it builds the object name `<screen>.E<n>`, such as `SCR-SHELL-02.E1`.
C4: A-TEST-1 MUST check, for each built screen, that every E clause listed as built has a control with that object name, and that its fixed wording is the wording of the clause.
C5: A-TEST-1 MUST save a window picture of each built screen in the state of its mockup, 1440 × 900 at scale 1 for a window and at natural size for a dialog, in the light theme, and offer it as a download of the CI run.
C6: The check MUST list the E clauses of a screen that are not built yet, and MUST NOT fail for them.
V1: Renaming a button or removing an element that is listed as built fails the check and names the screen and the clause.
