---
id: F-FEAT-2
title: Live ghost preview
status: active
version: 0.2.0
rev: 0
page: FEAT.FEAT
slot: features
order: 2
requires: [F-FEAT-1]
source: [SRC-15#p16, SRC-15#p35, SRC-15#p36, SRC-15#p45, SRC-15#p57, SRC-16#p5, SRC-16#p6, SRC-16#p12]
hash: 739d6b4e2130
pins: [definition@0.5.1]
---

G1: A member sees the result of every tool before accepting it.
C1: Every tool that changes the solid shows its result as a translucent ghost while the member drags or types (Must, FT-4).
C2: Dragging and typing are equivalent: the value follows the drag, and a typed number, unit, expression or parameter moves the ghost.
C3: Dragging an extrude into the body turns it into a cut, and back again when dragged out.
C4: A value that cannot be built shows a red ghost and a one-line reason, and leaves the model unchanged.
C5: Nothing changes in the model until the member commits; cancelling leaves no trace.
AC1: While a 40 mm rectangle on a face is dragged, the ghost and the value follow the pointer, and the ghost appears within 100 ms of each change (UC-1) (SRC-15#p57).
AC2: Typing a value gives the same ghost and the same final solid as dragging to that value (UC-1).
AC3: Dragging from outside the body to inside it changes the operation from join to cut, and this can be seen before committing (UC-1).
AC4: A fillet radius that is too large for its edge shows a red ghost with the reason; the model itself does not change (UC-1) (SRC-16#p6).
AC5: Cancelling a tool leaves the model and its history exactly as they were (UC-1).
