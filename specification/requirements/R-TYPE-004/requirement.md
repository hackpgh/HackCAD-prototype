---
id: R-TYPE-004
title: Main window with fixed regions
status: active
version: 0.10.11
rev: 2
page: REQ.TYPE
slot: reqs
order: 4
source: [F-TYPE-3.C1, F-TYPE-3.C2, SRC-16#p3, SRC-16#p4, SRC-16#p5, SRC-16#p10]
constrained_by: [A-UI-1]
design: [SCR-SHELL-02]
requires: [R-TYPE-003]
hash: 152a29dca667
refs: [A-UI-1]
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST show every project in one window with the twelve regions workspace tabs, project type chip, command search, context toolbar, model tree, library rail, viewport, view cube, properties panel, hint bar, history timeline and status bar, in the places the design gives.
C2: A-UI-1 MUST keep each region in the same place in every workspace and change only its contents.
C3: A-UI-1 MUST work from a window of 1280 × 800, and collapse the side panels to icon rails when the window is narrower than 1440 px times the interface scale.
C4: A-UI-1 MUST give every region and control a stable object name, so that acceptance scripts can find them.
C5: A-UI-1 MUST remember the window size and panel widths per member, and return a window to the visible area when a screen is no longer connected.
C6: A-UI-1 MUST show in a region whose tools are not built yet only its name and its empty text.
C7: A-UI-1 MUST stay responsive during core work: a click or key is acknowledged within 100 ms.
V1: The twelve regions are found by name in every workspace at the same position.
