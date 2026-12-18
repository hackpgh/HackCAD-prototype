---
id: F-TYPE-5
title: Picture toolbar
status: active
version: 0.5.1
rev: 1
page: FEAT.TYPE
slot: features
order: 5
source: [SRC-15#p33, SRC-16#p8, SRC-16#p11, SRC-16#p33, SRC-28#p21, SRC-28#p22, SRC-29#p10]
requires: [F-TYPE-3]
hash: 63342eb9c629
pins: [definition@0.4.0]
refs: [UC-1, UC-2]
---

G1: A newcomer can tell what a tool does before trying it.
C1: Each tool can be shown with a before-and-after picture, its name and a few words (UF-109). Should.
C2: Pictures show for a new member, who starts in guided mode, to make the app friendly to newcomers; the member can hide them with "Hide tool pictures" (and bring them back with "Show tool pictures") for a compact view that still shows them on a short pause (UF-109). Should.
C3: Once a member knows the tools, the app offers the compact view once and never changes it by itself (UF-109). Should.
C4: The same picture stands for a tool everywhere it is named (UF-110). Should.
AC1: On first start, with guided mode on and nothing chosen, every tool offered on the Model and tool-set toolbars shows a picture, a name and a description of three to five words, and the toolbar has a button "Hide tool pictures" (SRC-21#p2) (UC-1).
AC2: After "Hide tool pictures", the tools are compact buttons, the toolbar is at least 40 px lower than before, and pausing on a tool for 500 ms, but not 400 ms, shows the same card with its picture (UC-2).
AC3: The offer to go compact appears once, when every tool on the visible bar has been used at least 20 times, and any answer means it is not made again; the app never switches between the two views by itself (UC-2).
AC4: The choice survives a restart and follows the member to other computers that share their profile; once made it holds whatever guided mode is set to, and it applies to the history timeline's pictures too (UC-2).
