---
id: R-CAM-003
title: Work zero, marker and explanations
status: active
version: pending
rev: 2
page: REQ.CAM
slot: reqs
order: 3
source: [F-CAM-1.AC2, F-CAM-1.C3]
constrained_by: [A-CAM-1, A-REND-1, A-HELP-1]
design: [DLG-CAM-01.E4, DLG-CAM-01.E5, SCR-CAM-01.E5, DLG-CAM-01.I2, UXR-CAM-002.C1]
requires: [R-CAM-002]
hash: 1c68e5158820
pins: [specification@0.20.9]
refs: [A-CAM-1, A-REND-1, A-UI-1]
---

C1: A-CAM-1 MUST let the zero be set to the top or the bottom of the stock at any of nine positions (four corners, four edge middles, the centre), or to a picked point on the surface of the stock.
C2: A-CAM-1 MUST default to the top, front-left corner.
C3: A-CAM-1 MUST express every coordinate of a setup relative to the job's zero as the blank lies in that setup, with X to the right, Y to the back and Z up.
C4: A-REND-1 MUST draw the zero on the stock as three labelled axes that stay the same size on screen at any zoom.
C5: A-UI-1 MUST show the one-sentence explanations of Zero and Stock margin on hover and on keyboard focus.
C6: A-CAM-1 MUST mark the job's simulation out of date when the zero changes.
V1: Changing the zero from a corner to the centre moves every coordinate by half of the blank.
