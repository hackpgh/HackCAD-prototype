---
id: R-TYPE-013
title: Step cards
status: active
version: pending
rev: 2
page: REQ.TYPE
slot: reqs
order: 13
source: [F-TYPE-4.C2, F-TYPE-4.C4, F-APP-4.C3, SRC-16#p10, SRC-16#p11]
constrained_by: [A-HELP-1, A-UI-1]
design: [SCR-HELP-02, UC-HELP-01]
requires: [R-TYPE-009, R-APP-016]
hash: 5a95b778ce63
pins: [specification@0.21.4]
refs: [A-HELP-1, A-UI-1]
---

C1: A-HELP-1 MUST hold, for every tool with more than one step, an ordered step list in which each step has a text and a condition on the tool's state.
C2: A-UI-1 MUST show the list at the top of the properties panel while guided mode is on, with done steps ticked and the first open step marked.
C3: A-HELP-1 MUST tick a step when its condition holds, whatever the order, and untick it when it no longer holds.
C4: A-UI-1 MUST NOT block any field or button because a step is open, other than a commit that lacks an input.
C5: A-UI-1 MUST keep Why lines visible with guided mode off.
V1: Doing the steps of a tool in reverse order ticks them all.
