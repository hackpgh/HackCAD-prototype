---
id: SCR-CAM-06
title: Tool library
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-3]
satisfies: [F-CAM-3.AC1, F-CAM-3.AC5]
hash: 154a2a0af24e
pins: [definition@0.2.0]
---

E1: Space bits | space tool library | Picture, shop name, drawer, type, diameter and flutes; filter by type and size
E2: All bits | built-in library | The same list for bits that the space does not own, marked "Not in the space"
E3: Bit editor | tool | Type, diameter, angle or corner radius, cutting length, reach, shank, flutes, chip load per material, shop name, drawer
E4: Job tools | job | The numbers T1, T2 and so on used by this job, with Renumber tools
S1: state empty: no space library is connected → the built-in bits are shown with "Connect the space library to see what is in the drawers"
S2: state invalid: an edited value is impossible → the field says why, such as "The cutting length cannot be longer than the reach"
I1: entry: Choose another in SCR-CAM-02, or Settings ▸ Tool library
I2: Add bit opens the editor with the size and angle that the operation needs already filled in
A1: The list is a table with sortable headings, usable with the arrow keys
<!-- file: prose.md -->
Lists what is in the drawers, so that a member can match the screen to the bit in their hand.
