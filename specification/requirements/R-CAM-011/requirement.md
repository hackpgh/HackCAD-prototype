---
id: R-CAM-011
title: Outline cuts with holding tabs
status: active
version: pending
rev: 1
page: REQ.CAM
slot: reqs
order: 11
source: [F-CAM-2.AC2, F-CAM-2.C2]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E7]
requires: [R-CAM-010]
hash: 85373dc8f072
pins: [specification@0.21.4]
refs: [A-CAM-1]
---

C1: A-CAM-1 MUST cut outside the line for an outer outline and inside for an opening, offset by the tool's radius, with no more than 0.02 mm cut into the part.
C2: A-CAM-1 MUST add tabs by default to every through cut that would release a piece: four tabs, 6 mm wide and 2 mm high, spaced evenly and kept out of corners; at most half of the stock's thickness high, and fewer where four do not find room.
C3: A-CAM-1 MUST lift the tool over each tab so that its full width and height remain, measured after the tool's radius has been taken into account.
C4: A-CAM-1 MUST warn when tabs are turned off on a cut that releases a piece.
C5: A-CAM-1 MUST keep the warning on the operation and on the setup sheet.
C6: A-CAM-1 MUST refuse tabs higher than the stock or so wide that they touch each other.
C7: A-CAM-1 MUST lead in and out of the cut along a ramp of at most 3 degrees that stays outside the part.
V1: After the outline the part is joined to the blank by four tabs of the stated size.
