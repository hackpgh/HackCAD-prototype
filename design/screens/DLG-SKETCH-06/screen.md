---
id: DLG-SKETCH-06
title: Sketch origin
status: active
version: 0.16.3
rev: 1
maturity: draft
area: SKETCH
serves: [F-SKT-12]
satisfies: [F-SKT-12.AC4, F-SKT-12.AC5]
over: SCR-SKETCH-01
source: [SRC-43]
hash: c5f47fbca9d7
pins: [definition@0.11.0]
refs: [SCR-PARAM-02, SCR-SKETCH-01]
---

E1: X field | the origin's x in the sketch's own axes, in the project's units | the letter of the axis stands left of it, the same as at the end of the bottom ruler (SCR-SKETCH-01.E17); a number, a parameter or a formula as SCR-PARAM-02 takes it, with what a formula comes to below the field; shows the plane's 0,0 as 0 until an origin is set
E2: Y field | the origin's y in the sketch's own axes, in the project's units | below E1 and as E1; its letter is that at the top of the left ruler, so Z on the Front plane, and Y and Z on the Right plane, and x and y on a face or a plane beside the project's origin
E3: Reset button | fixed label | at the left; puts the origin back at the plane's 0,0 and closes the dialog; disabled while no origin is set
E4: Done button | fixed label | at the right, the default button; keeps the origin as typed and closes the dialog
S1: state refused: a field holds something that is not a number, a parameter or a formula → the field is red with its reason under it, the focus goes back to it, and the origin stays as it was; a name that the project does not have is asked about and made, as SCR-PARAM-02 does, in the same undo step
S2: state unchanged: the fields equal the origin now in force → Done only closes
I1: entry: Set origin… in the right-click menu of the origin mark, a point or an empty place of the sketch (SCR-SKETCH-01.I21); a small window with a title bar, at least 300 px wide, beside the point clicked and wholly on the screen, with the fields holding the origin in force; it grows when a result or a reason appears below a field
I2: Enter or Done sets the origin as one undo step and moves no shape; the rulers count from it at once; a formula is worked out once, so the origin does not follow its parameters later; Esc, a click elsewhere, or a change of the origin or the sketch from elsewhere closes the dialog and changes nothing
A1: focus starts in E1; Tab moves to E2, Reset and Done; the fields are announced with their axis name
