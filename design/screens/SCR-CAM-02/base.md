---
id: SCR-CAM-02
title: Operation panel
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-2, F-CAM-3 (E3 E4 E5 E6 S2), F-CAM-7 (E8)]
satisfies: [F-CAM-2.AC3, F-CAM-2.AC4, F-CAM-2.AC6, F-CAM-3.AC1, F-CAM-3.AC2, F-CAM-3.AC3, F-CAM-3.AC4, F-CAM-7.AC4]
hash: 796a18dd94f1
pins: [definition@0.2.0]
---

E1: Name and explanation | operation type | Such as "Bore: widens a hole to an exact size by circling inside it"
E2: Shape, side and depth | model feature | Read from the model, shown in purple if from a parameter; a typed value replaces it for this operation and shows Reset to model
E3: Recommended bit | tool library | Picture, shop name and drawer, such as "1/4 in flat upcut · drawer B3", with Use this tool and Choose another
E4: Why line | recommendation | One line, such as "Fits the 3/4 in slot, and clears chips upwards"
E5: Feeds | presets | Gentle, Normal and Fast, with spindle speed, feed, plunge and chip load always shown and editable; a capped value says "Limited by the machine"
E6: Missing bit card | recommendation | "No 82° countersink in the space library. A 90° V-bit leaves the screw head about 0.01 in proud." with Use 90° V-bit (marked Safe choice) and Add bit
E7: Tabs | contour only | On, number, width and height; tabs can be dragged along the outline
E8: Cannot reach | geometry and bit | Amber line and marks in the viewport where the bit does not fit, with Use a smaller bit
S1: state ready: a bit is chosen and the path is made → path drawn and time for this operation shown
S2: state needs a bit: nothing suitable → E6 replaces E3
S3: state problem: no safe path → red reason, such as "The slot is 5 mm wide and this bit is 6.35 mm"
I1: entry: click an operation, or add one from the toolbar with geometry selected
I2: Enter applies; Escape restores the values from before the panel was opened
I3: After a substitution, "Tool numbers skip from T4 to T6" offers Renumber tools
A1: Presets are one radio group; its name is read with the resulting feed and unit
A2: The safe choice is marked by a word, not only by colour
<!-- file: prose.md -->
One operation at a time, with the recommended bit, its reason and its numbers together.
