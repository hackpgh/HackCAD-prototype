---
id: F-HIST-3.CR-1
target: F-HIST-3
kind: clarification
version: 0.5.1
date: 2026-12-18
issue: "#232"
summary: "definition audit: criteria brought in line with what is built (#232)"
from: 203a875e2ecf
to: e13ee0d0983a
---

## Clauses

@ AC5 replace
- Pictures can be hidden, which leaves a compact history (UC-1).
+ The button "Hide step pictures" leaves each step with its name and value only, and the history bar is less than half as high; the button then reads "Show step pictures" and brings them back. In a window lower than the low-window limit the pictures are left out whatever the choice, and return when the window is high again (UC-1).
@ AC6 insert after AC5
+ The side-by-side comparison opens with the V key on the step the pointer rests on and closes with V or Esc; its left side is the chosen step, labelled with its place ("Step 4 of 7 · Extrude 2"), its right side is the finished part, or the part as rolled back; the button "Cameras linked" becomes "Cameras separate" when unlinked; drawing or dragging on the left side makes no step (UC-2).

## Files

(none)
