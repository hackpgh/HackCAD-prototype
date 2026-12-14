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
<!-- file: TC-1.md -->
---
id: TC-1
title: A missing or reworded element fails
verifies: [C3, C4, C6]
---

**Given** the main window, with SCR-SHELL-02.E13 listed as built and SCR-SHELL-02.E8 not listed (Qt Test).
**When** the check runs, then again after the "Edit" menu is renamed, then again after the object name is removed.
**Then** the first run passes and lists E8 as not built yet; the second and third fail and name SCR-SHELL-02.E13.
<!-- file: TC-2.md -->
---
id: TC-2
title: Fusion style on every system
verifies: [C1, C5]
---

**Given** the app started on Windows, macOS and Linux in the light theme (Qt Test).
**When** the style's name is read and the main window is captured.
**Then** the name is `fusion` on all three, and the run offers a picture of 1440 × 900 pixels.
<!-- file: prose.md -->
**Requirement.** The app is drawn in one style, Fusion, on Windows, macOS and Linux. Every screen is built to its mockup in the design, and each part of it carries the name of the clause that describes it, so a test can find it and a reviewer can compare it. Parts that later issues will build are listed, not failed.

**Rationale.** Screens are built one issue at a time, each by a fresh reader of the documents. A drawing leaves less to interpret than words do, and stable names tie each control to its clause. The picture is for a person to put beside the mockup; pixel comparison is only between the app's own pictures (ADR-7). Keeping the list of built clauses in a test data file is assumed.

**Verification.** The check passes on the screens built so far, and fails when wording changes or an element goes missing.
