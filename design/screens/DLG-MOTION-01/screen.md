---
id: DLG-MOTION-01
title: Gear pair
status: active
version: pending
rev: 2
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-1, F-MOT-3 (E9)]
satisfies: [F-MOT-1.AC1, F-MOT-1.AC4, F-MOT-3.AC6]
hash: 443712fbabad
pins: [definition@0.12.4]
---

E1: Ratio | member | First field, such as 3 : 1; when whole teeth cannot give it, a line below says "Whole teeth give 3.143 : 1 instead of 3.141 : 1, with 21 and 66 teeth." and the field keeps what was asked for
E2: Tooth size | member | "Fine", "Medium" or "Coarse", with the module beside it and "At least 12 teeth on this printer"
E3: Teeth | result | 20 "and" 60, editable
E4: Place on | pick | "Flat face", which a click in the view picks, or "Two shafts", shafts or round holes, the small gear first; with two shafts the distance is "fixed by the shafts" and shown with a lock
E5: Distance | result | "40 mm between centres"
E6: More | member | Closed at first: "Module", "Pressure angle", "Backlash" and "Width", each explained in one line on hover; backlash reads "from your printer" until another is typed, and then has "Use the printer's"
E7: Offers | fit result | A button for each pair that fits instead, with its ratio, teeth and tooth size, such as "2.48 : 1 (23 and 57 teeth) · Medium teeth"; a click takes it
E8: Mesh preview | geometry | Both gears drawn meshing, with the contact enlarged, in the panel; the view shows both outlines where they will stand
E9: Kind | - | Spur by default; Bevel, Worm and Cam open with their own fields. Not built yet (#113)
S1: state fits: → E8 with a check mark
S2: state does not fit: → E7, and OK unavailable
I1: entry: Gear in the Motion tools of Model, or "Make gears" in Assembly; it opens in Assembly, and OK goes on to the new link, where the teeth are checked and a motor is added. "Change the gears" at the link opens it again for the same gears
I2: Dragging the pinion in the viewport while the panel is open moves it around the large gear at a fixed distance; Esc during the drag puts it back
A1: Ratio is read as "3 to 1"
