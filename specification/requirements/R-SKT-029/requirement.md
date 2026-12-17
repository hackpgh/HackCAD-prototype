---
id: R-SKT-029
title: All four angles are shown before one is placed
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 29
source: [F-SKT-8.C2, F-SKT-8.AC1, F-SKT-8.AC2]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-028]
design: [SCR-SKETCH-04.E2, SCR-SKETCH-04.E7]
hash: 433e12ed73e3
pins: [specification@0.10.28]
---

C1: A-SOLV-1 MUST return four candidates for two lines that meet, or would meet if extended: the inside angle α of the corner, the outside angle 360° − α, and the angle 180° − α on either side.
C2: A-UI-1 MUST show the four candidates as ghost labels in their places, with the one under the mouse in bold.
C3: A-UI-1 MUST place the bold candidate on a click.
C4: A-SOLV-1 MUST keep the dimension on the candidate that was placed, whatever the angle's value becomes, for values above 0° and below 360°.
C5: A-UI-1 MUST offer on a placed angle's menu "Flip to" for each of the other values.
C6: A-SOLV-1 MUST change a flipped dimension's value to that of the new candidate without moving any geometry.
C7: A-SOLV-1 MUST read a plain number in an angle field as degrees.
V1: At a 105° corner the four labels, the placed value and the geometry after a flip are read.
