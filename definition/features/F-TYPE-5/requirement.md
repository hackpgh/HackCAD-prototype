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
