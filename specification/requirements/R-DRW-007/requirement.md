---
id: R-DRW-007
title: Suggest a section for hidden depths
status: active
version: pending
rev: 1
page: REQ.DRW
slot: reqs
order: 7
source: [F-DRW-2.C4, F-DRW-2.AC4]
constrained_by: [A-DRW-1, A-UI-1]
design: [SCR-DRAW-01.E5]
requires: [R-DRW-006]
hash: d562cefdbabc
pins: [specification@0.12.6]
refs: [A-DRW-1, A-UI-1]
---

C1: A-DRW-1 MUST find a hidden depth when a pocket or blind hole of the drawn part has its floor visible in no view as a solid edge seen from the side, and no section passes through it; a detail does not count as a view, and parts from the library are left out.
C2: A-UI-1 MUST show one suggestion per sheet, "This part has hidden depths", with the button "Add a section", which starts Section with a line through the largest such feature, and the button "Not on this sheet", which dismisses it.
C3: A-UI-1 MUST NOT show the suggestion again on a sheet after the member dismisses it, also when the project is opened again.
V1: The suggestion appears for a part with a blind pocket, not for a plain plate, and stays dismissed.
