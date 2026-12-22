---
id: F-CAM-1
title: Jobs, setups and two-sided flips
status: active
version: 0.2.0
rev: 0
page: FEAT.CAM
slot: features
order: 1
source: [SRC-15#p25, SRC-15#p34, SRC-15#p20, SRC-15#p53, SRC-15#p57, SRC-20#p18, SRC-20#p22, SRC-16#p24]
requires: [F-FAB-1, F-XCH-4]
hash: e8c326cc3381
pins: [definition@0.11.2]
---

G1: A member can describe a CNC job (which machine, what blank, where zero is, which sides are cut) without knowing CNC vocabulary first, and can flip the blank without losing its position.
C1: A job names a machine, a stock blank, a work zero and one or more setups, each holding an ordered list of operations (CM-1, Must).
C2: The stock is the part plus a margin, an item from the stock library, or another body of the part such as the as-cast body (Must; SRC-22#p14, step 12).
C3: Zero and stock margin each have a one-line explanation, and zero is shown as a marker on the stock (UF-26, Must).
C4: A flipped setup turns the blank about the X or Y axis and locates it on registration pins placed on that axis (CM-1, MX-3, Must).
C5: The flip is shown as a short animation, the pin holes are checked against each other, and the flip direction is printed on the setup sheet (UF-27, Must).
C6: Each side can be exported as DXF or SVG with one layer per cutting depth, for use in other CAM software (MX-3, Must).
AC1: With the 20 x 14 in table top and a 1/2 in margin, the job's blank is 21 x 15 in, it is reported to fit the Shapeoko 3 XL, and one setup is created with an operation for every machining feature on the model (SRC-20#p18, step 16) (UC-1).
AC2: The zero marker is visible on the top front-left corner of the stock, and the explanation of Zero and of Stock margin can be read without leaving the job (SRC-20#p18, step 16) (UC-1).
AC3: A blank larger than the machine's travel is refused with both sizes stated (UC-1).
AC4: Adding a setup flipped on X drills two registration pin holes first in setup A, puts the recess pocket and then the outline with tabs in setup B, and reports that the pin holes line up (SRC-20#p22, step 20) (UC-2).
AC5: A pin hole that would not return to the same place after the flip is reported with the size of the error, and the job cannot be posted until it is corrected (UC-2).
AC6: Exporting a side gives one closed-contour file per side with the cutting depth in each layer's name (UC-3).
N1: The work zero is where the member touches off the bit on the real blank. HackCAD cannot see where the blank sits on the machine, so it checks sizes, not position.
