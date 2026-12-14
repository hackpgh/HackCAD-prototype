---
id: SCR-WOOD-03
title: Joinery
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-3, F-WOOD-8 (S3 I5)]
satisfies: [F-WOOD-3.AC1, F-WOOD-3.AC2, F-WOOD-3.AC3, F-WOOD-3.AC5]
source: [SRC-16#p20, SRC-26#p10]
hash: 040bb3ac70a6
pins: [definition@0.2.0]
---

E1: Joint type | — | picture list: "Dado", "Rabbet", "Mortise and tenon", "Dowel", "Pocket hole", "Box joint"
E2: Parts | the selection | "Side gets the groove · Shelf goes in", with "Swap"
E3: Sizes | defaults from the parts' thickness | the fields of the chosen type, such as "Tenon thickness 1/4", "Length 1", "Shoulders all round"
E4: Apply to all | similar pairs found | "Apply to all 4 aprons"
E5: Result line | after OK | "8 joints · 4 parts got longer", and the parts are highlighted
S1: state needs parts: fewer than two parts selected → "Pick two parts that meet"
S2: state cannot join: the parts do not meet, or the type does not suit them → the type is grey with the reason, "A box joint needs two parts that meet at a corner"
S3: state gap or overlap after the joint → amber outline with its size and "Fix fit"
I1: entry: select two or more parts ▸ "Joinery"
I2: choose a type → the ghost of both parts changes at once
I3: "Swap" → the groove moves to the other part
I4: Enter commits both parts in one step; one Undo removes the joint
I5: Fix fit → the part in the joint is resized to close the gap
A1: each picture has the joint's name; the result line is announced
<!-- file: prose.md -->
One tool for six joints. Both parts change in the preview, because that is the thing to understand.
