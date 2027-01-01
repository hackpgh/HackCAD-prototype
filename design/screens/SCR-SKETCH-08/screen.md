---
id: SCR-SKETCH-08
title: Interface sketch panel
status: active
version: pending
rev: 2
area: SKETCH
serves: [F-SKT-11]
satisfies: [F-SKT-11.AC5]
source: [SRC-15#p31, SRC-18#p22, SRC-18#p37, SRC-28#p8]
maturity: draft
hash: e25f1c749373
pins: [definition@0.12.4]
refs: [SCR-PARAM-02]
---

E1: Interface sketch command | on a selected joint's right-click menu in the list of joints | opens a sketch on the face of the still part where the parts meet; for a joint that has one, opens that again
E2: Adds it | the part that gets the shape added | a dropdown of the joint's two parts
E3: Cuts it | the other part | a text that follows E2; a swap arrow beside it exchanges the two
E4: Fit | Clearance, Running, Slip or Press | under it the field Per side with the number of the fit, which can be typed over, the profile that the number comes from, and a magnified section that shows the gap
E5: Depth | how far the shape stands out of one part and into the other (SCR-PARAM-02) | one value for both
S1: state no shape: nothing closed is drawn → OK is disabled; "Draw the shape of the join"
S2: state does not fit: a side cannot be built, or the cut would break through the part → red ghost with the reason, such as "The cut goes through Lid, which is only 2 mm thick."; OK is disabled
I1: entry: right-click a joint ▸ Interface sketch; editing the step in the history of either part opens the same panel
I2: the panel stays open beside the sketch; Finish sketch applies both sides together as one undo step, as OK does; Cancel takes a new sketch back; leaving for another tab closes the panel and keeps the sketch
A1: the two parts are named in every label, such as "Adds it: Front half"
