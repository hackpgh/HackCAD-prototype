---
id: F-HIST-5
title: Final result while sketching
status: active
version: 0.2.0
rev: 0
page: FEAT.HIST
slot: features
order: 5
requires: [F-HIST-4, F-FEAT-2]
source: [SRC-15#p30, SRC-15#p62, SRC-16#p7, SRC-16#p29, SRC-18#p21, SRC-24#p4, SRC-28#p7, SRC-28#p8, SRC-29#p10]
hash: ca741a68203f
---

G1: A member editing an old sketch sees what the change does to the finished part while they work.
C1: Editing a sketch that already made a solid shows the finished part by default, and the member can switch to the part as it was at that step (Must, UF-84).
C2: The solid follows the sketch shortly after a drag pauses and after every typed value, without slowing the drag itself (Must, UF-85).
C3: The previous shape stays visible as an outline, so the change can be judged before the sketch is finished.
C4: When a part is too heavy to follow along, the solid is rebuilt when the member lets go, and HackCAD says so.
AC1: Opening the footprint sketch of the finished toaster body shows the finished body, not the plain sketch (UC-1) (SRC-24#p4, step 3).
AC2: After a drag pauses for about 150 ms, or a value is typed, the finished part is rebuilt to match; the sketch itself follows the pointer all the time (UC-1).
AC3: The outline of the faces that changed stays visible, dashed, until the sketch is finished (UC-1).
AC4: When a rebuild takes longer than about one second, rebuilding waits until the member lets go, and a hint says why (UC-1).
AC5: If the change makes a later step impossible, the last good solid stays visible and the sketch stays editable (UC-1).
<!-- file: prose.md -->
**Problem.** In Fusion, opening a sketch rolls the model back and hides the result, so members change a number, finish, look, and go back again. Members have asked for years to see the result while sketching.

**Change.** The finished part stays visible while its old sketch is edited. It is rebuilt in the background when a drag pauses and after each typed value, and the old outline stays as a dashed ghost for comparison. On heavy parts the rebuild waits until the drag ends, and the hint says so. One switch shows the part as it was at that step instead.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: See the finished part change while sketching
---

**Actor:** a member tuning the outline of a finished part.

**Precondition:** the sketch feeds later steps.

**Goal:** judge the effect of a drag or a value on the finished part before leaving the sketch.

**Outcome:** the member sees old and new shape together, and finishes the sketch knowing the result.
