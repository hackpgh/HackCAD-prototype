---
id: SCR-SKETCH-03
title: Corners panel
status: active
version: 0.8.18
rev: 2
area: SKETCH
serves: [F-SKT-7]
satisfies: [F-SKT-7.AC1, F-SKT-7.AC2, F-SKT-7.AC3, F-SKT-7.AC4, F-SKT-7.AC6]
source: [SRC-15#p40, SRC-18#p14, SRC-18#p15, SRC-18#p16]
maturity: draft
hash: 035055114185
pins: [definition@0.5.1, design@0.10.8]
refs: [SCR-PARAM-02]
---

E1: Corner map | a small copy of the shape with one button per corner, showing its group letter and colour | click chooses the corner and offers Own value beside Make equal while its group has more than one corner; drag a button onto another group's letter to join that group
E2: Grouping chips | All the same · Top / bottom · Left / right · Diagonals · Each its own | one click regroups every corner; the chip that matches the present grouping is highlighted
E3: Group row | letter and colour (A blue, B green), then the corner names in the group | one row per group
E4: Corner type | Round, Chamfer, Sharp | per group; Sharp hides the value field
E5: Value field | a number, a parameter or a formula (SCR-PARAM-02) | updates every corner of the group
E6: Corner badges in the canvas | the same letters as the map, small discs just outside each corner, while the shape is selected and no tool is active | same clicks and drags as the map
E7: Make equal | shown with two or more corners selected | joins them into the first one's group
S1: state rectangle or other closed shape with four corners: → all five chips
S2: state other shapes: not four corners → only All the same and Each its own
S3: state too large: the value does not fit its side → the field says "Too large: the corners take more than their side", the corners and the side are red, and "Largest that fits: 52.5" is a button under the field
S4: state no corners: a circle, ellipse or slot is selected → the panel is not shown
S5: state open shape: the outline is not closed → "Close this outline to set its corners"
I1: entry: select a closed sketch shape
I2: Alt-click a corner: it gets a group of its own at its present value
I3: Shift-click two corners, then Make equal
I4: clicking "Largest that fits" puts that value in the field
A1: each corner button reads "Top right corner, group C, 4 mm"; arrow keys move round the shape
