---
id: R-LIB-008
title: Approve parts for the space library
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 8
requires: [R-LIB-007]
source: [F-LIB-3.AC3, F-LIB-3.AC1, F-LIB-3.C2]
constrained_by: [A-LIB-1, A-PROF-1, A-UI-1]
design: [DLG-LIB-04.E1, DLG-LIB-04.E2, DLG-LIB-04.E3, DLG-LIB-04.E4, DLG-LIB-04.S1, DLG-LIB-04.S2, DLG-LIB-04.I1, SCR-LIB-01.S5]
hash: 5c86fd591ccf
pins: [specification@0.10.15]
---

C1: A-LIB-1 MUST put a part sent to the space library into its folder for requests, and show it only to its owner ("Waiting for approval") and to the admin.
C2: A-LIB-1 MUST treat as admin who can write to the approved folder of the space library, by the permissions of the network drive.
C3: A-UI-1 MUST let the admin try the part and its settings, approve it, or return it with a reason that is not empty.
C4: A-LIB-1 MUST move an approved part to its shelf for everyone, and a returned one back to its owner with the reason.
C5: A-LIB-1 MUST refuse approval of a part that does not build on the admin's computer.
C6: A-PROF-1 MUST hold the space's setting "Ask for approval", on by default; when it is off, parts MUST go to the shelf at once.
C7: A-LIB-1 MUST keep the earlier version of a part that is replaced, so that it can be brought back.
V1: A request goes through approval and return with two user accounts.
