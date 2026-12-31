---
id: SCR-CAM-06
title: Tool library
status: active
version: pending
rev: 3
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-3]
satisfies: [F-CAM-3.AC1, F-CAM-3.AC5]
hash: ced57bd50c23
pins: [definition@0.12.4]
refs: [SCR-CAM-02]
---

E1: Space bits | space library and the member's own | Shop name, drawer, type, diameter and flutes, with a picture; filter by type and size above the table
E2: All bits | starter set | The same list for bits that nobody has added, marked "Not in the space"; above it the line that this is the starter set of HackCAD, from the data of the makers, and does not say what the space has
E3: Bit editor | bit | "Shop name", "Drawer", "The bit is there", "Type", "Cut", the unit of the sizes, "Diameter", angle, corner radius, width of the tip (a V-bit) or pitch (a tap) where the type has one, "Cutting length", "Reach", "Shank", "Flutes", and for each material "Chip load", "Depth per pass" and "Spindle speed"; below them where the sizes and speeds come from and when that was read
E4: Job tools | job | The numbers of this job, such as T1 1/4 in flat upcut, with "Renumber tools" and, when they have a gap, a line such as "Tool numbers skip from T3 to T5"
E5: Buttons | bit | Add bit, Remove, Keep in with My library or Space library, Save (Add to library for a bit of the starter set), Close, and Use this bit when the library was opened for a cut; always in view, only E3 scrolls
S1: state empty: no space library is connected → the built-in bits are shown with "Connect the space library to see what is in the drawers: Settings, Files, Space folder."
S2: state invalid: an edited value is impossible → the field says why, such as "The cutting length cannot be longer than the reach"
S3: state unreachable: the space folder does not answer → the copy on this computer is shown with its day, or that there is none yet
I1: entry: Choose another in SCR-CAM-02, or Settings ▸ Tool library
I2: Add bit in SCR-CAM-02 opens the editor with the size and angle that the operation needs already filled in
I3: A bit of the starter set can be used for a cut only after somebody added it to a library, so that others know that it is there
A1: The list is a table with sortable headings, usable with the arrow keys
