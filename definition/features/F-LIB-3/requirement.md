---
id: F-LIB-3
title: Publishing, sample gallery, space library
status: active
version: 0.12.1
rev: 2
page: FEAT.LIB
slot: features
order: 3
requires: [F-LIB-1, F-APP-1, F-PRM-1]
source: [SRC-45, SRC-15#p18, SRC-15#p29, SRC-15#p48, SRC-15#p51, SRC-15#p58, SRC-16#p15, SRC-18#p31, SRC-18#p40, SRC-24#p25, SRC-25#p17]
hash: b023d848b7a9
pins: [definition@0.11.2]
refs: [UC-1, UC-2, UC-3]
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
AC3: A part published to the space library is on its shelf for other members at once; in a space that has turned approval on, it waits for the admin's approval before they see it (UC-1) (SRC-45, SRC-16#p15).
AC4: The flying toaster published as a sample with its motion study and pin map appears in the start-screen gallery, and opening it starts a new project from it (UC-2) (SRC-24#p25, step 24).
AC5: A project that uses shared parts opens and works when the network drive is not reachable (UC-1) (SRC-15#p48).
AC6: A suggested change reaches the owner and does not alter the shared part (UC-3).
AC7: When the space folder is unreachable or does not answer within 5 seconds, the start screen says that the space samples are offline and still shows the built-in samples and the member's own (UC-2).
N1: The sources disagree: the tutorial shows a published part on the shared shelf at once (SRC-25#p17), the UX design has it wait for approval (SRC-16#p15). The shelf at once is followed here: the space library is expected to be an open network share. Approval is off until a space turns it on, for example a business (SRC-45).
