---
id: F-HIST-3
title: Step pictures and Split view
status: active
version: 0.2.0
rev: 0
page: FEAT.HIST
slot: features
order: 3
requires: [F-HIST-1, F-VIEW-1]
source: [SRC-15#p33, SRC-15#p45, SRC-16#p9, SRC-16#p28, SRC-18#p20, SRC-28#p5, SRC-28#p6, SRC-28#p7]
hash: 203a875e2ecf
pins: [definition@0.4.3]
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
AC5: Pictures can be hidden, which leaves a compact history (UC-1).
<!-- file: prose.md -->
**Problem.** A list of names such as "Fillet 2" tells a novice nothing about which step spoiled the shape. Finding it means rolling back step by step.

**Change.** Each step carries a small three-quarter view of the part as it was after that step, with the step's own change in orange. Failed steps are red with a cross, and steps that could not be built are grey. The picture can be enlarged without moving the model, and any step can be put side by side with the finished part, with both views turning together.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Find the step that spoiled the shape
---

**Actor:** a member who sees a wrong shape.

**Precondition:** the part has several steps.

**Goal:** find the responsible step without rolling back through them all.

**Outcome:** the member recognises the step from its picture and opens it.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Compare a step with the finished part
---

**Actor:** a member checking what later steps did.

**Precondition:** the part has at least two steps.

**Goal:** look at an earlier state next to the final one from the same direction.

**Outcome:** both are visible together and turn together; nothing in the history has changed.
