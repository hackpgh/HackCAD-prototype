---
id: UXR-GEN-001
title: Every screen matches its mockup
status: active
version: 0.4.0
rev: 1
maturity: draft
area: GEN
serves: [F-APP-5, F-TYPE-3]
source: [SRC-33, SRC-16#p4]
hash: 10dcb950f432
pins: [definition@0.11.2, design@0.16.15]
refs: [SCR-SHELL-02]
---

C1: A built screen MUST have every element its mockup shows for the same state, with the same wording, kind of control, order, grouping and place in the window.
C2: Every screen MUST be drawn in Qt's Fusion style on all systems, in the light and the dark palette; only the menu bar follows the system (SCR-SHELL-02.E13).
C3: A window of 1440 × 900 SHOULD have its regions at the sizes the mockup shows: left panels 250 px wide, right panels 270 px wide.
C4: The numbered badges, the caption, the captioned panels drawn outside the window or on a grey ground to show another state, and the example content (project names, parts, values, dates and model pictures) are not part of the app and MUST NOT be copied into it as fixed content.
C5: A state without a mockup MUST follow its S clause and keep the layout of the mockup.
C6: Where a mockup and a clause of the same screen differ, the clause counts; the mockup MUST be corrected in the same issue.
C7: A change that moves, adds, removes or rewords an element MUST change the mockup in the same issue, with the reason in the change record.
V1: For each built screen a window picture at the mockup's size, theme and state is put beside the mockup, and every E clause is checked against both.
