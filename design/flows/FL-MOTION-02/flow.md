---
id: FL-MOTION-02
title: Lay out a belt drive
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MOTION
serves: [F-MOT-1]
realizes: [UC-MOTION-02]
hash: 2471e558856d
pins: [definition@0.11.1]
---

N1: start "The member drags a motor near a rail end" [DLG-MOTION-02] → N2
N2: action "The motor snaps to the rail end; the member chooses Belt side: Back and drags…" [SCR-MOTION-02] → N3
N3: action "The member turns on Add pulley: GT2 20T on shaft and clicks Place" → N4
N4: action "The member clicks Belt drive, then the motor's pulley, the idler and the…" [DLG-MOTION-02] → N5
N5: decision "a closed belt is chosen and no stock length fits?" → N11 "yes" | N6 "no"
N6: decision "the pulleys are not in one plane?" → N12 "yes" | N7 "no"
N7: decision "the belt would pass through a part?" → N13 "yes" | N8 "no"
N8: decision "the axis uses a lead screw or rack?" → N14 "yes" | N9 "no"
N9: action "The panel shows 40 mm per motor turn, the loop length, the length to buy and…" → N10
N10: end "The belt, its clamp and the link are stored, and the belt is on the BOM with…"
N11: end "the nearest stock length is used, with how far to move the idler"
N12: end "the panel gives the offset and offers Line up pulleys"
N13: end "the part is named and the belt is drawn in red"
N14: end "the member picks Lead screw or Rack in Links instead, and its pitch is read…"
