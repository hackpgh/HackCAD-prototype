---
id: R-TYPE-011
title: Show or hide toolbar pictures
status: active
version: 0.12.0
rev: 2
page: REQ.TYPE
slot: reqs
order: 11
source: [F-TYPE-5.AC1, F-TYPE-5.AC2, F-TYPE-5.AC3, F-TYPE-5.AC4, F-TYPE-5.C1, F-TYPE-5.C2, F-TYPE-5.C3, SRC-16#p11, SRC-16#p33, SRC-28#p22]
constrained_by: [A-UI-1]
design: [SCR-SHELL-05.E3, SCR-SHELL-05.E4, SCR-SHELL-05.E5, SCR-SHELL-05.E6, SCR-SHELL-05.I4, SCR-SHELL-05.I5, FL-SHELL-06]
requires: [R-TYPE-006, R-TYPE-009]
hash: 8d3c74bfede9
pins: [specification@0.10.28]
refs: [A-UI-1]
---

C1: A-UI-1 MUST show each tool as a card with picture, name and description while pictures are shown, on the Model and tool-set toolbars; the sketch toolbar keeps compact buttons with the card on rest.
C2: A-UI-1 MUST show compact buttons while pictures are hidden, and the same card after the pointer has rested on a button for 500 ms.
C3: A-UI-1 MUST show pictures by default while guided mode is on and hide them while it is off, until the member uses "Show tool pictures" or "Hide tool pictures"; from then on the member's choice applies.
C4: A-UI-1 MUST offer once, when every tool on the visible bar (not those in "More ▾" and not tools still to be built) has been used at least 20 times, to hide the pictures, and never again after an answer.
C5: A-UI-1 MUST NOT switch between the two views by itself.
C6: A-UI-1 MUST apply the same choice to the history timeline.
V1: The choice is the same after a restart and for each toolbar.
