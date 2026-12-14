---
id: SCR-SKETCH-08
title: Interface sketch panel
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-11]
satisfies: [F-SKT-11.AC5]
source: [SRC-15#p31, SRC-18#p22, SRC-18#p37, SRC-28#p8]
maturity: draft
hash: d1fe860bcf11
pins: [definition@0.2.0]
---

E1: Interface sketch command | on a selected joint's right-click menu | opens sketch mode on the plane where the parts meet
E2: Adds it | the part that gets the shape added | a dropdown of the joint's two parts
E3: Cuts it | the other part | follows E2; a swap arrow between them exchanges the two
E4: Fit | Clearance, Running, Slip or Press, with the number shown, or a typed clearance per side | a magnified section shows the gap
E5: Depth | how far the shape stands out of one part and into the other (SCR-PARAM-02) | one value for both
S1: state no shape: nothing closed is drawn → OK is disabled; "Draw the shape of the join"
S2: state does not fit: the cut would break through the part → red ghost with the one-line reason
I1: entry: select a joint ▸ Interface sketch
I2: the panel stays open beside the sketch; Finish sketch applies both sides together
A1: the two parts are named in every label, such as "Adds it: Front half"
<!-- file: prose.md -->
One panel for both sides of a join: which part gains the shape, which one loses it, and how much room is left between them.
