---
id: R-LIB-008
title: Approve parts for the space library
status: active
version: pending
rev: 2
page: REQ.LIB
slot: reqs
order: 8
requires: [R-LIB-007]
source: [SRC-45, F-LIB-3.AC3, F-LIB-3.AC1, F-LIB-3.C2]
constrained_by: [A-LIB-1, A-PROF-1, A-UI-1]
design: [DLG-LIB-04.E1, DLG-LIB-04.E2, DLG-LIB-04.E3, DLG-LIB-04.E4, DLG-LIB-04.S1, DLG-LIB-04.S2, DLG-LIB-04.I1, SCR-LIB-01.S5, SCR-LIB-01.E8, DLG-SHELL-03.E8]
hash: df47ed4e85eb
pins: [specification@0.20.18]
refs: [A-LIB-1, A-UI-1]
---

C1: A-LIB-1 MUST, in a space that asks for approval, put a part sent to the space library into its folder for requests, and show it only to its owner ("Waiting for approval") and to the admin.
C2: A-LIB-1 MUST treat as admin who can write to the approved folder of the space library, by the permissions of the network drive: HackCAD tries to make a file there.
C3: A-UI-1 MUST let the admin see the part built in each of its sizes with its settings and what changed, approve it, or return it with a reason that is not empty.
C4: A-LIB-1 MUST move an approved part to its shelf for everyone, and a returned one back to its owner with the reason.
C5: A-LIB-1 MUST refuse approval of a part that does not build on the admin's computer.
C6: A-LIB-1 MUST hold the space's setting "Ask for approval" in the approved folder, so that only the admin changes it, and take it as off when the folder holds no such setting; when it is off, parts, templates and samples MUST go to the shelf at once.
C7: A-LIB-1 MUST keep the earlier version of a part that is replaced, and let the admin bring it back from the part's details.
C8: A-UI-1 MUST let the admin switch "Ask for approval" in Settings, show it there to others as it is set, and show the badge for reviews only while something waits.
C9: A-LIB-1 MUST keep parts that already wait when approval is switched off as requests that the admin can still approve or return.
V1: A request goes through approval and return with two user accounts.
