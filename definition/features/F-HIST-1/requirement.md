---
id: F-HIST-1
title: Editable history timeline
status: active
version: 0.2.0
rev: 0
page: FEAT.HIST
slot: features
order: 1
requires: [F-FEAT-1, F-APP-2]
source: [SRC-15#p16, SRC-15#p17, SRC-15#p35, SRC-15#p39, SRC-15#p57, SRC-16#p5, SRC-16#p14, SRC-18#p20, SRC-18#p21, SRC-25#p6]
hash: 4333953a2269
pins: [definition@0.12.1]
---

G1: A member can see every step that built a part, in order, and can change, reorder or switch off any of them without starting again.
C1: Every modelling action is kept as an editable step in an ordered history (Must, PM-2).
C2: The member can roll the model back to any step, look at it there or insert new steps there, and return to the end.
C3: The member can move a step earlier or later, as long as everything it depends on still comes before it.
C4: The member can suppress a step: it stays in the history but has no effect until it is switched on again.
C5: A step that could not be built is shown on that step, not in a dialog that blocks work.
C6: A step built on a sketch that is still partly free is marked as such, and still works.
AC1: After a sketch, an extrude and a pattern are made, the history lists them in that order, each with its name and key value, and each can be opened for editing (UC-1) (SRC-25#p6, step 5).
AC2: Rolling back to a step shows the model exactly as it was after that step; returning to the end restores the finished model with no change to any value (UC-1).
AC3: A step added while rolled back takes its place there, and every later step is rebuilt after it (UC-1).
AC4: Reordering a step changes the build order and the model; a move that would put a step before something it depends on is refused and the reason names what it depends on (UC-2).
AC5: Suppressing a step removes its effect and keeps its settings; switching it on again gives the same model as before (UC-2).
AC6: A part with 50 steps rebuilds completely in under 1 s on the minimum supported computer, and an edit rebuilds only the steps it can affect (UC-2) (SRC-15#p57).
AC7: Every roll back, reorder, suppress and edit can be undone (UC-2).
N1: Conditional steps (Only when) are F-PRM-4; a step switched off by its condition looks like a suppressed one.
