---
id: SCR-WOOD-03
title: Joinery
status: active
version: 0.17.3
rev: 4
maturity: draft
area: WOOD
serves: [F-WOOD-3, F-WOOD-8 (S3 I5)]
satisfies: [F-WOOD-3.AC1, F-WOOD-3.AC2, F-WOOD-3.AC3, F-WOOD-3.AC5]
source: [SRC-16#p20, SRC-26#p10]
hash: 6fd341cad550
pins: [definition@0.12.3]
---

E1: Joint type | — | picture list: "Dado", "Rabbet", "Mortise and tenon", "Dowel", "Pocket hole", "Box joint"
E2: Parts | the selection | "Side gets the groove · Shelf goes in", with the button "Swap", which is grey with the reason where the parts cannot be exchanged, and a cross to pick other parts
E3: Sizes | defaults from the parts' thickness | the fields of the chosen type, such as "Tenon thickness" 1/4 in, "Length" 1 in, "Shoulders all round" 1/4 in and "Gap for glue"; the main sizes also stand beside the joint in the view
E4: Apply to all | similar pairs found | "Apply to all 8 places like this"
E5: Result line | after OK, until the next action | "✓ 8 joints · 4 parts got longer" in the properties, or at the bottom of the view when those are folded away; the parts are highlighted, each with its note, such as "+1 in tenon, 2 ends"
S1: state needs parts: fewer than two parts selected → "Pick two parts that meet"
S2: state cannot join: the parts do not meet → both are outlined in amber and the panel says how far apart they are, "The parts don't meet: they are 3/4 in apart"; a type does not suit them → it is grey with the reason, "A box joint needs two parts that meet at a corner"
S3: state gap or overlap after the joint → outline in the view, amber for a gap, red and hatched for an overlap, and in the properties "The joint does not fit" with the largest place, its size and "Fix fit"; further places are counted, "2 more places: open Test fit"
S4: state refused: the joint would leave too little wood, or the two parts are joined already → the panel says why, and "OK" is grey
I1: entry: select two or more parts ▸ "Joinery"
I2: choose a type → the ghost of both parts changes at once
I3: "Swap" → the groove moves to the other part
I4: Enter, in the panel or in the view, commits both parts in one step; one Undo removes the joint, or all that were made together
I5: Fix fit → the part in the joint is resized until it fits, in one undoable step; when a parameter sets its length the panel says which, and nothing changes
A1: each picture has the joint's name; the result line is announced
