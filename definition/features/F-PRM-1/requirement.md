---
id: F-PRM-1
title: Named parameters and =name fields
status: active
version: 0.2.0
rev: 0
page: FEAT.PRM
slot: features
order: 1
source: [SRC-15#p16, SRC-15#p17, SRC-15#p39, SRC-16#p10, SRC-16#p13, SRC-18#p3, SRC-18#p4, SRC-18#p5, SRC-18#p6, SRC-22#p4, SRC-23#p3, SRC-25#p3, SRC-25#p8, SRC-27#p3]
requires: [F-APP-1]
hash: 6a19a77fc3b7
pins: [definition@0.12.1]
---

G1: A member sets a size once, gives it a name, and changes it in one place.
C1: Must: name a number and use the name wherever a number can be typed (PM-1, PM-5).
C2: Must: calculate a value from other values, also with mixed units (PM-1).
C3: Must: create a parameter from scratch, by typing a new name in a value field, from an existing dimension, or from several equal dimensions at once (PM-5).
C4: Must: show each value that comes from a parameter with its name, and show where else the parameter is used (PM-5).
C5: Must: refuse a formula that refers back to itself, naming the loop.
C6: Must: ask what should replace a parameter that is in use when it is deleted.
C7: Must: hold yes/no values as well as numbers, and keep parameters in named groups.
AC1: With travel = 500 and rail_len = travel + 100, rail_len is 600, and setting travel to 1000 makes it 1100 (UC-1). (SRC-27#p3, step 2)
AC2: The ten values grid, unit_h, units_x, units_y, units_h, wall, dividers, magnets, plate_x and plate_y are entered in two groups, with magnets as yes (UC-1). (SRC-25#p3, step 2)
AC3: Typing a name that does not exist in a dimension asks for its value and creates it (UC-2). (SRC-24#p4, step 3)
AC4: 3 in + 5 mm gives 81.2 mm (UC-1).
AC5: Giving a = b + 1 when b = a - 1 is refused with both names in the loop, and neither value changes (UC-1).
AC6: Changing wall from 2 to 2.4 changes every one of its ten uses (UC-1). (SRC-18#p3)
AC7: Deleting a parameter that three sizes use leaves those sizes either at their current number or driven by another parameter, as the member chose (UC-1).
