---
id: SCR-SKETCH-07
title: Linked sketch chip and banner
status: active
version: pending
rev: 2
area: SKETCH
serves: [F-SKT-11]
satisfies: [F-SKT-11.AC1, F-SKT-11.AC2]
source: [SRC-15#p31, SRC-18#p21, SRC-28#p8, SRC-28#p9]
maturity: draft
hash: 908327c2b9df
pins: [definition@0.12.4]
---

E1: Chain chip | "Linked · Hole pattern in Plate" | beside the drawing of the selected instance in the view; in the tree and in the history a small chain on its row and its step, with the same words on hover; a click goes to the source
E2: Unlink | Unlink, Go to its source, Place again… | on the right-click menu of the instance in the tree, in the history and in the view; Unlink turns the instance into a normal copy, Place again… moves, turns or mirrors it
E3: Source banner | "Changes affect 3 parts" with the part names on hover | above the canvas while a linked-to sketch is being edited
S1: state in step: → the instance draws in the part's normal sketch style with a small chain icon and no handles
S2: state source broken: the source cannot be solved → the instance keeps its last shape; the chip and the chains turn red, with the reason after the words
I1: double-clicking an instance opens the source, not the instance
A1: the chip reads "Linked sketch, source Hole pattern in Plate", and with S2 the reason after it
