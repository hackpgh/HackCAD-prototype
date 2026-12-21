---
id: F-HIST-5
title: Final result while sketching
status: active
version: pending
rev: 3
page: FEAT.HIST
slot: features
order: 5
requires: [F-HIST-4, F-FEAT-2]
source: [SRC-15#p30, SRC-15#p62, SRC-16#p7, SRC-16#p29, SRC-18#p21, SRC-24#p4, SRC-28#p7, SRC-28#p8, SRC-29#p10]
hash: c729cf2c19d4
refs: [UC-1]
---

G1: A member editing an old sketch sees what the change does to the finished part while they work.
C1: Editing a sketch that already made a solid shows the finished part by default, and the member can switch to the part as it was at that step (Must, UF-84).
C2: The solid follows the sketch 150 ms after a drag pauses and after every typed value, without slowing the drag itself (Must, UF-85).
C3: The previous shape stays visible as an outline, so the change can be judged before the sketch is finished.
C4: When a part is too heavy to follow along (one rebuild takes longer than 1 second), the solid is rebuilt when the member lets go, and HackCAD says so.
AC1: Opening the footprint sketch of the finished toaster body shows the finished body, not the plain sketch (UC-1) (SRC-24#p4, step 3).
AC2: After a drag pauses for about 150 ms, or a value is typed, the finished part is rebuilt to match; the sketch itself follows the pointer all the time (UC-1).
AC3: The outline of the faces that changed stays visible, dashed, until the sketch is finished (UC-1).
AC4: When a rebuild takes longer than about one second, rebuilding waits until the member lets go, and a hint says why (UC-1).
AC5: If the change makes a later step impossible, the last good solid stays visible and the sketch stays editable (UC-1).
AC6: Fifty edits made in quick succession give one finished solid, and a result that is out of date by the time it is ready is never shown (UC-1).
AC7: While the solid is rebuilt, the sketch, the keyboard and the pointer keep answering; nothing in the window waits for the rebuild (UC-1).
AC8: A switch Result / At this step is shown while the sketch is open and starts at Result each time; At this step shows the part as it was just before the steps that use the sketch, without moving the rollback position (UC-1).
AC9: After a rebuild above 1 second the hint says "Large part: it rebuilds when you let go"; two rebuilds in a row under 0.5 second, or opening the sketch again, return to rebuilding after a pause (UC-1).
AC10: The banner of an edited step stays readable in windows from 1280 down to 360 px wide with letters at 130 %: its text ends in an ellipsis where there is no room and the tooltip holds all of it (UC-1).
