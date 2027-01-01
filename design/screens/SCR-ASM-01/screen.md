---
id: SCR-ASM-01
title: Assembly workspace
status: active
version: pending
rev: 9
maturity: draft
area: ASM
kind: Workspace
serves: [F-ASM-1, F-ASM-2 (E3 E5 E7 I3), F-ASM-3 (E6), F-ASM-4 (E8)]
satisfies: [F-ASM-1.AC1, F-ASM-1.AC2, F-ASM-1.AC3, F-ASM-1.AC4, F-ASM-2.AC1, F-ASM-2.AC2, F-ASM-2.AC5, F-ASM-3.AC5, F-ASM-4.AC3, F-ASM-4.AC4]
hash: ff14ed40bfb7
pins: [definition@0.12.4]
refs: [DLG-MOTION-06, SCR-ASM-04]
---

E1: Assembly toolbar | fixed | Insert, New sub-assembly, Open, Dissolve, Export assembly, Joint, Position, Links, Explode, Interference, Print BOM; later also Motion
E2: Assembly tree | instances | Parts and sub-assemblies with process chip and quantity; folded groups show "Gantry · 24 parts"
E3: Joints list | joints and links | Under the tree while there are joints, "Joints of the assembly": type mark, the two part names and limits; "added automatically" on joints made for touching parts, "not needed" on one that others make up for, "cannot be held" on one that does not fit any longer; links stand under them with their kind and ratio, "incomplete" on one that has lost a joint; double-click changes one, Delete takes it away. Above them a warning for each lift mechanism whose result is not green, with its name, the result and the range, "Too light · range 14 to 22 lb"; a click opens DLG-MOTION-06
E4: Folded group | sub-assembly | Drawn as a simplified shape while another part is being edited
E5: Joint suggestion | connectors | A part dropped from the library is shown in place with "Enter to accept · Tab for next (1 of 4)"; Esc leaves it where it was dropped; what is offered is always a fixed joint
E6: Process filter | chips | "Show" and a chip for each process that a placed part has, above the tree; several can be on, and "Showing 12 of 31" appears beside them while one is; a sub-assembly with such parts is unfolded in the tree and says "Frame · 6 of 6 parts"; the view and the choice stay as they are
E7: Make it move | selected part in Model | Button in the part's menu and properties; places the parts that are not placed yet and opens this workspace with the Joint panel and the part already picked
E8: Placement count | part constraints | In the status block: "6 placed · 2 free", with "1 partly placed" between them while there is one; what there is none of is left out. How the parts are marked is on SCR-ASM-04
E9: Properties of a placed part | the chosen instance | Name, "Made from", "Position X", "Position Y", "Position Z", "Turn about X", "Turn about Y", "Turn about Z", "Placed as" with Part and Reference, "Show in the view", "Stays still"
S1: state empty: nothing is placed → "Nothing is placed yet · Choose Insert to place a part, or insert one from the library"
S2: state simplified: folded groups are drawn simply → the status block says "Simplified: Gantry"
S3: state missing source: an instance's source cannot be found → dashed outline, a triangle with its name, "1 missing" in the status block, and Use another part in the properties
I1: entry: the Assembly tab (Ctrl/Cmd+2), or Make it move in Model
I2: Dragging a part moves it only as its joints and positioning constraints allow; a part held by a fixed joint moves the whole fixed group
I3: M opens the Joint panel; Escape leaves it
I4: Double-clicking a sub-assembly, in the view or in the tree, opens it in place, with the rest dimmed; Esc closes it
A1: The tree and the Joints list are separate regions in the focus order; a joint is read as "Slider, Carriage on Rail, 0 to 500 millimetres"
A2: Selected parts can be nudged along a free direction with the arrow keys, by the display step, with Shift by a hundred of them; Page Up and Page Down move them up and down
