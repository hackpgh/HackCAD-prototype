---
id: F-VIEW-5
title: Status block
status: active
version: 0.12.1
rev: 1
page: FEAT.VIEW
slot: features
order: 5
source: [SRC-15#p33, SRC-16#p7, SRC-28#p20, SRC-28#p21]
requires: [F-VIEW-1, F-SKT-10]
hash: 0b5f401a9429
pins: [definition@0.11.2]
refs: [UC-1]
---

G1: A member can always tell what extra things the view is showing, in one place that never covers the model.
C1: One small block counts the references, free parts and faded parts in view (UF-112). Should.
C2: Opened, it lists them, and each reference can be shown, hidden, copied into the sketch or removed (UF-112). Should.
C3: It stays out of the way: small when closed, always in the same place, and remembered per member (UF-112). Should.
AC1: With two references and two free parts, the closed block reads "2 REF · 2 free" (UC-1).
AC2: Hiding a reference from the block hides it from view without removing it (UC-1).
AC3: With nothing to report, the block takes no space (UC-1).
AC4: A click on the block or the B key opens and closes the list, it closes when the pointer leaves it or another tool starts, and it opens a project as the member last chose with a click or B (UC-1).
