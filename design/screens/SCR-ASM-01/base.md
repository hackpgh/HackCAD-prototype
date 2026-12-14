---
id: SCR-ASM-01
title: Assembly workspace
status: active
version: 0.1.0
rev: 0
maturity: draft
area: ASM
kind: Workspace
serves: [F-ASM-1, F-ASM-2 (E3 E5 E7 I3), F-ASM-3 (E6), F-ASM-4 (E8)]
satisfies: [F-ASM-1.AC1, F-ASM-1.AC2, F-ASM-1.AC3, F-ASM-1.AC4, F-ASM-2.AC1, F-ASM-2.AC2, F-ASM-2.AC5, F-ASM-3.AC5, F-ASM-4.AC3, F-ASM-4.AC4]
hash: 4ed2be35e954
pins: [definition@0.2.0]
---

E1: Assembly toolbar | fixed | Insert, New sub-assembly, Joint, Position, Links, Motion, Explode, Interference, Print BOM
E2: Assembly tree | instances | Parts and sub-assemblies with process chip and quantity; folded groups show "Gantry · 24 parts"
E3: Joints list | joints and links | Type mark, the two part names and limits; "added automatically" on joints made for touching parts
E4: Folded group | sub-assembly | Drawn as a simplified shape while another part is being edited
E5: Joint suggestion | connectors | Ghost of the part in place with "Enter to accept · Tab for next (1 of 4)"
E6: Process filter | chips | Row of chips above the tree; several can be on, and "Showing 12 of 31" appears beside them
E7: Make it move | selected part in Model | Button in the part's menu and properties; opens this workspace with the Joint panel and the part already picked
E8: Placement count | part constraints | In the status block: "6 placed · 2 free"
S1: state empty: one part or none → "Drag parts here from the tree or the Library"
S2: state simplified: folded groups are drawn simply → the status block says "Simplified: Gantry"
S3: state missing source: an instance's source cannot be found → grey outline, red triangle and Find file
I1: entry: the Assembly tab (Ctrl/Cmd+2), or Make it move in Model
I2: Dragging a part moves it only as its joints allow; a part held by a fixed joint moves the whole fixed group
I3: M opens the Joint panel; Escape leaves it
I4: Double-clicking a sub-assembly opens it in place, with the rest dimmed
A1: The tree and the Joints list are separate regions in the focus order; a joint is read as "Slider, Carriage on Rail, 0 to 500 millimetres"
A2: Selected parts can be nudged along a free direction with the arrow keys, by the display step
<!-- file: prose.md -->
Where parts are put together, joined, moved and checked.
