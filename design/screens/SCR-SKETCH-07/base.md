---
id: SCR-SKETCH-07
title: Linked sketch chip and banner
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-11]
satisfies: [F-SKT-11.AC1, F-SKT-11.AC2]
source: [SRC-15#p31, SRC-18#p21, SRC-28#p8, SRC-28#p9]
maturity: draft
hash: bc18c7ea6a1b
pins: [definition@0.2.0]
---

E1: Chain chip | "Linked · Hole pattern in Plate" | on the instance, in the tree and in the history; a click goes to the source
E2: Unlink | on the chip's menu and the instance's right-click menu | turns the instance into a normal copy
E3: Source banner | "Changes affect 3 parts" with the part names on hover | above the canvas while a linked-to sketch is being edited
S1: state in step: → the instance draws in the part's normal sketch style with a small chain icon and no handles
S2: state source broken: the source cannot be solved → the instance keeps its last shape; the chip turns red with the reason
I1: double-clicking an instance opens the source, not the instance
A1: the chip reads "Linked sketch, source Hole pattern in Plate"
<!-- file: prose.md -->
The signs that tell a linked sketch from an ordinary one, and the warning before its source is changed.
