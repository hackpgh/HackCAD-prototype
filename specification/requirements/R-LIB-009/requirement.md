---
id: R-LIB-009
title: Publish a part with open and locked settings
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 9
requires: [R-LIB-007, R-LIB-004]
source: [F-LIB-3.AC1, F-LIB-3.AC2, F-LIB-3.C1]
constrained_by: [A-LIB-1, A-PRM-1, A-EVAL-1, A-UI-1, M-LIB-1]
design: [DLG-LIB-01.E1, DLG-LIB-01.E2, DLG-LIB-01.E3, DLG-LIB-01.E4, DLG-LIB-01.E5, DLG-LIB-01.E6, DLG-LIB-01.E7, DLG-LIB-01.E8, DLG-LIB-01.E9, DLG-LIB-01.S1, DLG-LIB-01.S2, DLG-LIB-01.S3, DLG-LIB-01.S4]
hash: 3eb9a84091b9
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST list all parameters of the part with a tick for "others can change this", a label and an optional smallest and largest value.
C2: A-LIB-1 MUST store the part with every step and parameter it depends on, and nothing else of the project.
C3: A-PRM-1 MUST refuse, in an inserted copy, values for locked settings and values outside the limits, and name the limits.
C4: A-EVAL-1 MUST build every named size before publishing, and A-UI-1 MUST keep Publish off while one fails.
C5: A-LIB-1 MUST record owner, date and version, starting at 1 and one higher with each publication by the owner.
C6: A-LIB-1 MUST refuse a name that another owner already uses on the shelf.
C7: A-LIB-1 MUST leave the member's project unchanged, and offer My library when the space library cannot be written.
V1: The Gridfinity bin is published, inserted and changed by a second member.
