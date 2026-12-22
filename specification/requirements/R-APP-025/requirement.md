---
id: R-APP-025
title: Everything from the keyboard, announced to screen readers
status: active
version: pending
rev: 1
page: REQ.APP
slot: reqs
order: 25
source: [F-APP-5.AC4, F-APP-5.C4, SRC-15#p58, SRC-16#p34, SRC-16#p35]
constrained_by: [A-UI-1, A-HELP-1]
design: [UXR-SHELL-003, SCR-SHELL-02.A1, SCR-SHELL-02.A2, SCR-SHELL-06.A1, UXR-SHELL-004.C5]
requires: [R-TYPE-004, R-VIEW-003]
hash: 3af1b758bd24
pins: [specification@0.19.7]
refs: [A-UI-1]
---

C1: A-UI-1 MUST make every command available from the keyboard, by a shortcut, a menu or command search.
C2: A-UI-1 MUST follow the focus order toolbar, tree, viewport, properties, timeline, and show a visible focus ring on the focused control.
C3: A-UI-1 MUST step through the faces and edges of the current body with the arrow keys when the viewport has the focus, and select with Enter.
C4: A-UI-1 MUST ignore single-letter shortcuts while a text or value field has the focus.
C5: A-UI-1 MUST give every panel, control and value field an accessible name, and value fields their unit.
C6: A-UI-1 MUST announce the stepped-to geometry ("Top face of Extrude 1") and each tool result ("Extrude 2 added, 12 mm").
C7: A-UI-1 MUST follow the key map in the design, and its tests MUST refuse two commands with the same key in the same context.
V1: A part is made from start screen to saved file without a pointer.
