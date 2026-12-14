---
id: UXR-GEN-001
title: Every screen matches its mockup
status: active
version: 0.3.0
rev: 0
maturity: draft
area: GEN
serves: [F-APP-5, F-TYPE-3]
source: [SRC-33, SRC-16#p4]
hash: c1ca1c6128e2
pins: [definition@0.3.0]
---

C1: A built screen MUST have every element its mockup shows for the same state, with the same wording, kind of control, order, grouping and place in the window.
C2: Every screen MUST be drawn in Qt's Fusion style on all systems, in the light and the dark palette; only the menu bar follows the system (SCR-SHELL-02.E13).
C3: A window of 1440 × 900 SHOULD have its regions at the sizes the mockup shows: left panels 250 px wide, right panels 270 px wide.
C4: The numbered badges, the caption and the example content (project names, parts, values, dates and model pictures) are not part of the app and MUST NOT be copied into it as fixed content.
C5: A state without a mockup MUST follow its S clause and keep the layout of the mockup.
C6: Where a mockup and a clause of the same screen differ, the clause counts; the mockup MUST be corrected in the same issue.
C7: A change that moves, adds, removes or rewords an element MUST change the mockup in the same issue, with the reason in the change record.
V1: For each built screen a window picture at the mockup's size, theme and state is put beside the mockup, and every E clause is checked against both.
<!-- file: prose.md -->
A description in words can be built in many ways. The mockups fix one, so that two people building two screens end up with the same app.

A mockup is a drawing, not a photograph: fonts and spacing differ a little between systems, so it is compared by eye and by element, not pixel by pixel. The app's own pictures are what later builds are compared with pixel by pixel.

The mockups share one set of parts (the window, toolbars, chips and cards) in `design/mockups/`, so a change to a shared part changes every drawing that uses it.
