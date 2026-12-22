---
id: UC-HELP-01
title: Make a part with guidance
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
serves: [F-TYPE-4, F-APP-4]
realizes: [F-TYPE-4.UC-1, F-APP-4.UC-1]
satisfies: [F-TYPE-4.AC1, F-TYPE-4.AC2, F-APP-4.AC1]
persona: [all]
screens: [SCR-SHELL-02, SCR-HELP-01, SCR-HELP-02]
flow: FL-HELP-01
source: [SRC-16#p10, SRC-16#p11, SRC-16#p12]
hash: a53ef6bc60ca
pins: [definition@0.11.2, design@0.16.15]
---

G1: Use an unfamiliar tool correctly the first time.
P1: Guided mode is on.
T1: The member opens an empty project or starts a tool.
S1: SCR-HELP-01 says "Click a plane or a face to start"; the member clicks the top plane and presses S.
S2: The member draws a shape; the hint moves on to the next action.
S3: The member starts a tool with several steps; SCR-HELP-02 lists them and ticks each one as it is done.
S4: After three uses of a tool its hint is shorter; after six it no longer shows.
X1: S3 — the member does the steps in another order → the card marks the first one not yet done
X2: S4 — the member wants the hints back → Help ▸ Reset hints
O1: The part is made, and the member's progress with each tool is stored in their profile.
