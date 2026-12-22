---
id: R-APP-016
title: Hint bar and first actions
status: active
version: 0.20.18
rev: 2
page: REQ.APP
slot: reqs
order: 16
source: [F-APP-4.AC1, F-APP-4.C1, F-APP-4.C3, F-APP-4.C4, SRC-16#p5, SRC-16#p10, SRC-16#p11, F-APP-4.AC7, F-APP-4.AC8]
constrained_by: [A-HELP-1, A-UI-1]
design: [SCR-HELP-01, UXR-SHELL-006, UXR-SHELL-001.C2]
requires: [R-TYPE-004]
hash: c755057faddc
pins: [specification@0.12.6]
refs: [A-HELP-1, A-UI-1]
---

C1: A-HELP-1 MUST give exactly one hint for the active tool, its state and the selection: one sentence that names the next action, with its shortcut when it has one.
C2: A-UI-1 MUST change the hint within 100 ms of the action it asks for being done.
C3: A-HELP-1 MUST have a hint for every state of every registered tool and for every workspace with no tool active.
C4: A-UI-1 MUST ask for the pick in the hint bar when a tool is started without what it needs.
C5: A-UI-1 MUST show, in every empty panel, tree and list, what it is for and the first action to take.
C6: A-HELP-1 MUST give a one-line reason with every value that HackCAD recommends, and A-UI-1 MUST show it under the value.
C7: A-UI-1 MUST let a tool put up to three choice buttons in the hint bar.
V1: A test that walks the tool register finds no tool state without a hint.
