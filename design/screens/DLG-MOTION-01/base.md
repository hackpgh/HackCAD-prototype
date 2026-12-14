---
id: DLG-MOTION-01
title: Gear pair
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-1, F-MOT-3 (E9)]
satisfies: [F-MOT-1.AC1, F-MOT-1.AC4, F-MOT-3.AC6]
hash: e72f2b1b83df
pins: [definition@0.2.0]
---

E1: Ratio | member | First field, such as 3 : 1
E2: Tooth size | member | Fine, Medium or Coarse, with the module beside it and "At least 12 teeth on this printer"
E3: Teeth | result | 20 and 60, editable
E4: Place on | pick | A face, or two shafts; with two shafts the distance is fixed and shown with a lock
E5: Distance | result | "40 mm between centres"
E6: More | member | Module, Pressure angle and Backlash, each explained in one line on hover; backlash reads "from your printer"
E7: Offers | fit result | Buttons such as "2.48 : 1 (23 and 57 teeth)" and "Coarse teeth"
E8: Mesh preview | geometry | Both gears drawn meshing, with the contact enlarged
E9: Kind | - | Spur by default; Bevel, Worm and Cam open with their own fields
S1: state fits: → E8 with a check mark
S2: state does not fit: → E7, and OK unavailable
I1: entry: Gear ▸ Pair in the Motion tools
I2: Dragging the pinion in the viewport moves it around the large gear at a fixed distance
A1: Ratio is read as "3 to 1"
<!-- file: prose.md -->
Starts from what members know, the ratio, and keeps engineering terms one click away.
