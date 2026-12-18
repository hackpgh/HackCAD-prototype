---
id: F-TYPE-5
title: Picture toolbar
status: active
version: 0.2.0
rev: 0
page: FEAT.TYPE
slot: features
order: 5
source: [SRC-15#p33, SRC-16#p8, SRC-16#p11, SRC-16#p33, SRC-28#p21, SRC-28#p22, SRC-29#p10]
requires: [F-TYPE-3]
hash: eb074771bdc8
pins: [definition@0.4.0]
---

G1: A newcomer can tell what a tool does before trying it.
C1: Each tool can be shown with a before-and-after picture, its name and a few words (UF-109). Should.
C2: Pictures show by default with guided mode and can be hidden for a compact view that still shows them on a short pause (UF-109). Should.
C3: Once a member knows the tools, the app offers the compact view once and never changes it by itself (UF-109). Should.
C4: The same picture stands for a tool everywhere it is named (UF-110). Should.
AC1: With guided mode on, every tool offered has a picture, a name and a description of three to five words (SRC-21#p2) (UC-1).
AC2: In the compact view, pausing on a tool for half a second shows the same picture (UC-2).
AC3: The offer to go compact appears once, after each tool has been used 20 times, and declining it means it is not made again (UC-2).
AC4: The choice follows the member to other computers that share their profile (UC-2).
<!-- file: prose.md -->
**Problem.** Words such as fillet, shell and chamfer mean nothing to someone new, while a small picture explains them at once. Pictures also take room that experienced members want back.

**Change.** Each tool can appear as a card with a before-and-after picture, its name and a few words, such as "Round an edge". This is the default while guided mode is on. Members can hide the pictures for a compact view, where pausing on a tool for half a second still shows its picture. After each tool on the bar has been used about 20 times, the app offers the compact view once. It never switches by itself. The choice is stored per member. One picture represents a tool everywhere it is named, so what a member learns in one place works in all of them.

**Done when.** With guided mode on, every tool has a picture and three to five words; a half-second pause shows it in compact view; the offer is made once; and the choice follows the member.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Recognise a tool by its picture
---

**Actor:** New member. **Precondition:** The member knows the shape they want but not the tool's name.

**Goal:** Pick the right tool the first time.

**Outcome:** The chosen tool does what its picture showed.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Get the space back
---

**Actor:** Member who knows the tools. **Precondition:** Pictures are showing.

**Goal:** See more of the model without losing the help.

**Outcome:** The tools take less room and each picture is still one pause away.
