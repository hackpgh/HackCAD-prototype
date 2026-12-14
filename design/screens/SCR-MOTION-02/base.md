---
id: SCR-MOTION-02
title: Links and drive
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-1]
satisfies: [F-MOT-1.AC2, F-MOT-1.AC5, F-MOT-1.AC6]
hash: 914c032249c7
pins: [definition@0.2.0]
---

E1: Links menu | - | Gear pair, Belt drive, Lead screw, and Rack and pinion
E2: Link details | link | The parts, the ratio or travel per turn, and Reverse direction
E3: For the firmware | motor | Steps per mm or per degree, with microstepping
E4: Drive | motor or joint | Speed from the part, such as 60 rpm, editable, with a Turn handle to move it by hand
E5: Drive together | several screws | Ties screws to one motion
E6: Check mesh | gear link | Runs one full turn and reports
E7: Drive this gear | gear's right-click menu | Motor list, with the slot length, ±1.5 mm by default
E8: Rail-end snap | motor near a rail | Belt side: Front or Back, and a dimension that can be dragged or typed
S1: state linked: → details as above
S2: state incomplete: a linked joint was deleted → red triangle with Repair or Delete link
S3: state loop: the new link would fight another → "This joint is already driven by Belt drive" and it is not added
I1: entry: click a link in the Joints list, or the Links menu
A1: The Turn handle has a number field beside it
<!-- file: prose.md -->
Everything about how one movement drives another, and the numbers that the firmware needs.
