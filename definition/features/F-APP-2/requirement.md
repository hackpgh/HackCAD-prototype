---
id: F-APP-2
title: Undo, autosave and crash recovery
status: active
version: 0.12.0
rev: 2
page: FEAT.APP
slot: features
order: 2
source: [SRC-45, SRC-15#p18, SRC-15#p45, SRC-15#p57, SRC-16#p1, SRC-16#p6]
requires: [F-APP-1]
hash: ac4e731a6bc0
refs: [UC-1, UC-2]
pins: [definition@0.12.1]
---

G1: Mistakes and crashes cost a member nothing.
C1: Every change to a project can be undone and redone, without a limit, across sketches and the model (AP-1). Must.
C2: Undo keeps working after moving between workspaces and after an autosave (AP-1). Must.
C3: Work in progress is saved automatically every 60 seconds, without touching the file the member last saved (AP-1). Must.
C4: After a crash the app offers the work back, including what was done since the last autosave (AP-1). Must.
C5: A failure in one feature is shown on that feature and never takes the project down. Must.
AC1: After 500 mixed sketch and model changes, undoing all of them returns the starting project and redoing all of them returns the final one (UC-1).
AC2: With the app killed at any moment, reopening it restores every change that was finished before the kill (UC-2).
AC3: A member who declines the recovered work gets the project exactly as last saved (UC-2).
AC4: Autosave never interrupts a drag or a typed value: while a recovery copy is being written, a change is held up by no more than 5 ms in an optimised build (UC-2).
AC5: A project file that is damaged, for which work saved automatically is still there, can be opened from that work; the damaged file stays as it is (UC-2). (SRC-45)
N1: The sources set a target of 99.5 % crash-free sessions (SRC-15#p3).
