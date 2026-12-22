---
id: F-HIST-3
title: Step pictures and Split view
status: active
version: 0.5.1
rev: 1
page: FEAT.HIST
slot: features
order: 3
requires: [F-HIST-1, F-VIEW-1]
source: [SRC-15#p33, SRC-15#p45, SRC-16#p9, SRC-16#p28, SRC-18#p20, SRC-28#p5, SRC-28#p6, SRC-28#p7]
hash: e13ee0d0983a
pins: [definition@0.11.2]
refs: [UC-1, UC-2]
---

G1: A member can see at a glance which step made the shape go wrong.
C1: Every step has a picture of the part as it was just after that step, with what the step changed picked out (Must, UF-111).
C2: A failed step and the steps that could not be built after it look different from good ones, and never by colour alone.
C3: The member can enlarge a step's picture without changing the model.
C4: The member can compare any step with the finished part side by side, turning both together or separately.
C5: All pictures of one part use the same direction and scale, so they compare like the frames of a film.
AC1: After an edit, the pictures of the edited step and every later step are renewed and the earlier ones are not; the old pictures stay until the new ones are ready (UC-1).
AC2: In each picture the faces made or changed by that step are orange; a failed step is red with a cross; later steps that were not built are grey (UC-1).
AC3: Looking at a step's enlarged picture leaves the model at the end of its history (UC-1).
AC4: In the side-by-side comparison, turning one view turns the other until they are unlinked; choosing another step changes only the earlier view (UC-2).
AC5: The button "Hide step pictures" leaves each step with its name and value only, and the history bar is less than half as high; the button then reads "Show step pictures" and brings them back. In a window lower than the low-window limit the pictures are left out whatever the choice, and return when the window is high again (UC-1).
AC6: The side-by-side comparison opens with the V key on the step the pointer rests on and closes with V or Esc; its left side is the chosen step, labelled with its place ("Step 4 of 7 · Extrude 2"), its right side is the finished part, or the part as rolled back; the button "Cameras linked" becomes "Cameras separate" when unlinked; drawing or dragging on the left side makes no step (UC-2).
