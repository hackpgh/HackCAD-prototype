---
id: F-VIEW-3
title: Section view
status: active
version: 0.2.0
rev: 0
page: FEAT.VIEW
slot: features
order: 3
source: [SRC-15#p18, SRC-18#p28, SRC-16#p28, SRC-20#p16]
requires: [F-VIEW-1]
hash: dde6b65c24db
pins: [definition@0.11.2]
---

G1: A member can look inside a part or assembly at any depth, to check walls, lips and clearances.
C1: The view can be sliced along a plane that the member picks and moves (VW-1). Must.
C2: The cut faces are filled and marked, so solid and empty are easy to tell apart. Must.
C3: A section changes only the view; the model and exports stay whole. Must.
AC1: A section through a box with a 2 mm wall shows the wall as a filled band 2 mm thick (UC-1).
AC2: Moving the section plane updates the view while it is being dragged (UC-1).
AC3: Closing the section brings back the whole model, and no step is added to the history (UC-1).
<!-- file: prose.md -->
**Problem.** Wall thickness, lips, sockets and fit gaps are invisible from outside, and members find mistakes there only after printing.

**Change.** The view can be sliced along a plane the member picks, then moves or flips. Cut faces are filled and marked, so solid and empty cannot be confused. The slice exists only on screen: the model, its history and its exports stay whole.

**Done when.** A section through a box with a 2 mm wall shows a filled band 2 mm thick; the view follows the plane as it is dragged; and closing the section restores the whole model with nothing added to the history.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Check a wall or a fit from inside
---

**Actor:** Member about to print an enclosure. **Precondition:** The part is closed or the parts are fitted together.

**Goal:** See the thickness and gaps inside.

**Outcome:** The member has seen the inside at the place that matters, and the model is unchanged.
