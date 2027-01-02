---
id: R-APP-023
title: Hints for eccentric spacers and belt tension
status: active
version: pending
rev: 1
page: REQ.APP
slot: reqs
order: 23
source: [F-APP-4.AC6, F-APP-4.C6, F-APP-4.C7, SRC-27#p11, SRC-27#p13, SRC-18#p37]
constrained_by: [A-HELP-1]
design: [SCR-HELP-01.S5, SCR-HELP-01.A2]
requires: [R-APP-016]
hash: baef08954887
pins: [specification@0.20.18]
refs: [A-HELP-1]
---

C1: A-HELP-1 MAY show, when a V-wheel kit with eccentric spacers is inserted or selected, an animation of the spacer turning until the wheel closes the gap to the rail.
C2: A-HELP-1 MAY show, when an idler's tension slot is made or selected, a note on setting belt tension, with a link to a help topic on the twang test.
C3: A-HELP-1 MUST show the first and last picture side by side instead of the animation when the system asks for reduced motion.
C4: A-HELP-1 MUST ship the animation and the topic with the app.
V1: Inserting the V-wheel kit in guided mode shows the animated hint.
