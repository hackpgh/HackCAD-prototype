---
id: F-HIST-4
title: Editing an earlier step
status: active
version: 0.2.0
rev: 0
page: FEAT.HIST
slot: features
order: 4
requires: [F-HIST-1, F-HIST-2, F-HIST-3]
source: [SRC-15#p30, SRC-16#p7, SRC-16#p28, SRC-16#p29, SRC-18#p2, SRC-18#p21, SRC-28#p5, SRC-28#p6]
hash: 9bf7d5687da2
pins: [definition@0.4.4]
---

G1: A member who edits something in the past always knows that they are in the past, what depends on it, and how to get back.
C1: While an earlier step is edited, HackCAD says which step it is and how many there are, and offers one action back to the end (Must, UF-83).
C2: An open sketch that feeds later steps lists those steps, and each can be opened from there without closing the sketch (Must, UF-81).
C3: A later step that an edit breaks is marked at once with a one-line reason, and the edit itself is never blocked (Must, UF-86).
C4: From any face the member can see the steps that made it, newest first, and edit one of them (Should, UF-82).
AC1: Opening the third of nine steps shows "Editing step 3 of 9" with the step's name until the member returns to the end (UC-1) (SRC-18#p2).
AC2: The sketch under an extrude, a fillet and a shell lists those three in build order; opening the shell from the list leaves the sketch open (UC-1).
AC3: A sketch change that makes the shell impossible is kept, and the shell is marked red with the reason, for example "wall thicker than the part" (UC-1) (SRC-28#p5).
AC4: Asking for the steps behind a rounded corner lists the fillet, then the extrude, then the sketch (UC-2).
