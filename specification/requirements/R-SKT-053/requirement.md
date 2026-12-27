---
id: R-SKT-053
title: The value fields show that they take typing
status: active
version: 0.18.0
rev: 0
page: REQ.SKT
slot: reqs
order: 53
source: [F-SKT-2.C7, F-SKT-2.AC9, SRC-41]
constrained_by: [A-UI-1, A-HELP-1]
requires: [R-SKT-008, R-SKT-009]
design: [SCR-SKETCH-01.E4, SCR-SKETCH-01.E16, SCR-SKETCH-01.I20]
hash: c406b18d48f0
pins: [specification@0.21.3]
---

C1: A-UI-1 MUST draw each value field at the cursor as a field, with a 1 px frame, its label before it and its value selected while the pointer sets it.
C2: A-UI-1 MUST show under the value fields the line "Type a value · Tab for the next · Enter to place" while a shape with value fields is drawn, until the member has typed into the value fields of three shapes, and again after Reset hints, and always in guided mode.
C3: A-HELP-1 MUST keep in the member's profile how many shapes the member has typed values into, up to three, and reset it with Reset hints.
C4: A-UI-1 MUST show − and + buttons after a count field such as Sides, change the count by one with them and with Up and Down while the shape is drawn, within the count's limits, and keep the shape where the pointer is.
C5: A-UI-1 MUST keep the polygon tool's last number of sides, typed or stepped, for the next polygon of the same sketch session.
C6: A-UI-1 MUST keep the fields, the line of C2 and the buttons of C4 clear of the buttons over the canvas and within the view.
V1: A newcomer cannot tell from the screen that the sizes can be typed, or must type to change the number of sides.
