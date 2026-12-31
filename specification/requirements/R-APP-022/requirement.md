---
id: R-APP-022
title: A 10-minute tutorial for each project type
status: active
version: pending
rev: 1
page: REQ.APP
slot: reqs
order: 22
source: [F-APP-4.AC4, F-APP-4.AC5, F-APP-4.C5, SRC-15#p2, SRC-15#p3, SRC-16#p11]
constrained_by: [A-HELP-1]
design: [SCR-SHELL-01.E10, SCR-HELP-04.S3]
requires: [R-APP-021]
hash: 64994c87183f
refs: [A-HELP-1]
---

C1: A-HELP-1 MUST ship four tutorials: phone stand (3D print), shelf (woodworking), ESP32 case (electronics) and drilled bracket (machining).
C2: A-HELP-1 MUST keep each tutorial to at most 12 steps.
C3: A-HELP-1 MUST have each tutorial include at least one sketch, one push-pull and one edit of an existing value, and end with that type's usual output: STL or 3MF, a printed plan, STL, and a PDF drawing.
C4: A-HELP-1 MUST ship everything the tutorials use inside the app, so that they run offline.
C5: A-HELP-1 SHOULD let a first-time member finish any of them within 10 minutes.
V1: CI plays all four from start to finish on the three systems.
