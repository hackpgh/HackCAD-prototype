---
id: F-TYPE-4
title: Guided mode
status: active
version: 0.2.0
rev: 0
page: FEAT.TYPE
slot: features
order: 4
source: [SRC-15#p4, SRC-15#p5, SRC-15#p19, SRC-15#p35, SRC-16#p1, SRC-16#p10, SRC-16#p11]
requires: [F-TYPE-1]
hash: 9098befaac61
pins: [definition@0.8.0]
---

G1: Each tool is taught at the moment it is used, and the teaching fades as the member succeeds.
C1: Guided mode is on for new members and can be turned off and on at any time (PT-2). Must.
C2: Tools with several steps show numbered steps that tick off as each is done (PT-2). Must.
C3: A tool's hints shorten after three successful uses and stop after six; the member can bring them back. Must.
C4: Error explanations and reasons behind recommendations never fade. Must.
C5: Guided mode and progress belong to the member, not the computer, including on shared lab computers. Must.
C6: With guided mode off, every tool is still there with the same results. Must.
AC1: A member's first project opens with guided mode on (SRC-20#p3, step 1) (UC-1).
AC2: After three successful uses a tool's hint is shorter, after six it is gone, and other tools' hints are unchanged (UC-1).
AC3: One member's progress or setting does not change what another member sees on the same computer (UC-2).
AC4: A part made with guided mode off is identical to one made with the same inputs with it on (UC-2).
