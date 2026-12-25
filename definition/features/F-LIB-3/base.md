---
id: F-LIB-3
title: Publishing, sample gallery, space library
status: active
version: 0.2.0
rev: 0
page: FEAT.LIB
slot: features
order: 3
requires: [F-LIB-1, F-APP-1, F-PRM-1]
source: [SRC-15#p18, SRC-15#p29, SRC-15#p48, SRC-15#p51, SRC-15#p58, SRC-16#p15, SRC-18#p31, SRC-18#p40, SRC-24#p25, SRC-25#p17]
hash: e8836192b039
pins: [definition@0.11.2]
---

G1: One member's finished work becomes everyone's starting point.
C1: A member can publish a part as a library part, choosing which settings others may change; the rest is locked (Should, LB-3).
C2: The space has a shared library on its network drive that its admin looks after; each member also has their own library (Should, LB-3).
C3: A whole project can be published as a sample project for the start screen (Should, LB-3).
C4: A shared part shows who owns it, and others can suggest a change (Could, UF-72).
C5: The Gridfinity sizes are available as a ready-made parameter set (Should, UF-70).
C6: Shared and downloaded library parts hold data only and cannot run anything (SRC-15#p58).
AC1: The storage bin published with five settings open and grid and unit_h locked appears on the Storage shelf for everyone, with a picture and its owner (UC-1) (SRC-25#p17, step 16).
AC2: Another member can place the published bin, change the five settings, and cannot change the locked ones (UC-1).
AC3: A part sent to the space library waits for the admin's approval before other members see it (UC-1) (SRC-16#p15).
AC4: The flying toaster published as a sample with its motion study and pin map appears in the start-screen gallery, and opening it starts a new project from it (UC-2) (SRC-24#p25, step 24).
AC5: A project that uses shared parts opens and works when the network drive is not reachable (UC-1) (SRC-15#p48).
AC6: A suggested change reaches the owner and does not alter the shared part (UC-3).
N1: The sources disagree: the tutorial shows a published part on the shared shelf at once (SRC-25#p17), the UX design has it wait for approval (SRC-16#p15). Approval is followed here and can be switched off by the space.
<!-- file: prose.md -->
**Problem.** Every makerspace reinvents the same bins, brackets and cases, because members' files stay on their own computers.

**Change.** A part can be published with a chosen set of open settings and the rest locked, to the member's own library or to the space's library on the network drive. The space library is looked after by an admin, who approves what others see. Whole projects can be published as samples on the start screen. Shared parts show their owner, and others can suggest changes. Nothing shared can contain program code, and projects keep a copy of what they use, so they work offline.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Publish a part for the space
---

**Actor:** a member with a finished parametric part.

**Precondition:** the part has parameters.

**Goal:** let others use the part at their own sizes without breaking it.

**Outcome:** after approval the part is on a shared shelf with its open settings, its picture and its owner.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Publish a sample project
---

**Actor:** a member with a finished project.

**Precondition:** the project is saved.

**Goal:** give others a working starting point.

**Outcome:** the project is in the gallery; opening it gives a new project and leaves the sample unchanged.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Suggest a change to someone's part
---

**Actor:** a member who found a better size or a mistake.

**Precondition:** the part is on a shared shelf.

**Goal:** tell the owner without changing the part for others.

**Outcome:** the owner sees the suggestion with its author and reason.
