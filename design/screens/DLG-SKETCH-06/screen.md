---
id: DLG-SKETCH-06
title: Sketch origin
status: active
version: 0.16.0
rev: 0
maturity: draft
area: SKETCH
serves: [F-SKT-12]
satisfies: [F-SKT-12.AC4, F-SKT-12.AC5]
over: SCR-SKETCH-01
source: [SRC-43]
hash: b6e3aeaf5777
pins: [definition@0.11.0]
---

E1: X field | the origin's x in the sketch's own axes, in the project's units | a number, a parameter or a formula as SCR-PARAM-02 takes it; shows the plane's 0,0 as 0 until an origin is set
E2: Y field | the origin's y in the sketch's own axes, in the project's units | as E1; on the Front plane its label reads Z, and on the Right plane the labels read Y and Z, as the rulers' axis names (SCR-SKETCH-01.E17)
E3: Reset button | fixed label | puts the origin back at the plane's 0,0 and closes the dialog
E4: Done button | fixed label | keeps the origin as typed and closes the dialog
S1: state refused: a field holds something that is not a number, a parameter or a formula → the field is red with its reason under it, and the origin stays as it was
S2: state unchanged: the fields equal the origin now in force → Done only closes
I1: entry: Set origin… in the right-click menu of the origin mark, a point or an empty place of the sketch (SCR-SKETCH-01.I21), opened beside the point clicked inside the view, with the fields holding the origin in force
I2: Enter or Done sets the origin as one undo step and moves no shape; the rulers count from it at once; Esc or a click elsewhere changes nothing
A1: focus starts in E1; Tab moves to E2, Reset and Done; the fields are announced with their axis name
