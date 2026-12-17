---
id: F-APP-2
title: Undo, autosave and crash recovery
status: active
version: 0.2.0
rev: 0
page: FEAT.APP
slot: features
order: 2
source: [SRC-15#p18, SRC-15#p45, SRC-15#p57, SRC-16#p1, SRC-16#p6]
requires: [F-APP-1]
hash: ab076488f3ca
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
AC4: Autosave never interrupts a drag or a typed value (UC-2).
N1: The sources set a target of 99.5 % crash-free sessions (SRC-15#p3).
<!-- file: prose.md -->
**Problem.** Novices learn by trying things. They only do that when a wrong step, or a crash on an old lab computer, cannot cost them their work.

**Change.** Every change can be undone and redone without a limit, whether it was made in a sketch, on the model or in another workspace. Work is saved automatically every 60 seconds to a recovery copy; the member's own file changes only when they save. The app also records each change as it happens. After a crash it reopens, offers the recovered work, and replays everything up to the last finished change. The member can decline and go back to the last saved version. If one feature cannot be built, the problem is shown on that feature and the rest of the project stays usable.

**Done when.** 500 mixed changes (a test size, assumed; there is no limit) undo to the start and redo to the end; killing the app at any moment loses no finished change; declining recovery gives the last saved project; and autosave never interrupts a drag or typing.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Try something and go back
---

**Actor:** Member. **Precondition:** A project with several changes made in sketches and on the model.

**Goal:** Explore an idea and return to how things were.

**Outcome:** The project is back at the chosen earlier state, and the idea can still be brought back.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Carry on after a crash
---

**Actor:** Member on a lab computer. **Precondition:** The app or the computer stopped while there was unsaved work.

**Goal:** Get the work back without redoing it.

**Outcome:** The project is restored up to the last finished change, or the member chooses the last saved version.
