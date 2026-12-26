---
id: F-VIEW-5
title: Status block
status: active
version: 0.2.0
rev: 0
page: FEAT.VIEW
slot: features
order: 5
source: [SRC-15#p33, SRC-16#p7, SRC-28#p20, SRC-28#p21]
requires: [F-VIEW-1]
hash: 2eef2c840200
pins: [definition@0.11.2]
---

G1: A member can always tell what extra things the view is showing, in one place that never covers the model.
C1: One small block counts the references, free parts and faded parts in view (UF-112). Should.
C2: Opened, it lists them, and each reference can be shown, hidden, copied into the sketch or removed (UF-112). Should.
C3: It stays out of the way: small when closed, always in the same place, and remembered per member (UF-112). Should.
AC1: With two references and two free parts, the closed block reads "2 REF · 2 free" (UC-1).
AC2: Hiding a reference from the block hides it from view without removing it (UC-1).
AC3: With nothing to report, the block takes no space (UC-1).
<!-- file: prose.md -->
**Problem.** References, unplaced parts and faded parts are easy to forget, and then the view looks wrong for no visible reason.

**Change.** One small block in a fixed corner counts what is special about the view, such as "2 REF · 2 free". Opened, it lists each reference with its source and lets the member show, hide, copy or remove it. It also lists the free parts and says whether parts in front are faded. It closes by itself when the member moves on, remembers its state per member, and takes no space when there is nothing to report.

**Done when.** Two references and two free parts read "2 REF · 2 free"; hiding a reference from the block hides it without removing it; and an ordinary view shows no block.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Understand what the view is showing
---

**Actor:** Member drawing over a reference. **Precondition:** The view contains references or free parts.

**Goal:** Find out what is only a reference and hide one of them.

**Outcome:** The member knows the count and the source of each, and the chosen reference is hidden.
