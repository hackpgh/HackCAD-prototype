---
id: F-MOT-1
title: Gear, belt, lead screw and rack links; drive
status: active
version: 0.2.0
rev: 0
page: FEAT.MOT
slot: features
order: 1
source: [SRC-15#p9, SRC-15#p17, SRC-15#p20, SRC-15#p23, SRC-15#p24, SRC-16#p16, SRC-16#p17, SRC-18#p27, SRC-22#p17, SRC-27#p5, SRC-27#p13, SRC-27#p14, SRC-27#p16, SRC-27#p18]
requires: [F-ASM-2]
hash: 9ed859fbbbe2
pins: [definition@0.12.4]
---

G1: A member can make gears, belts and screws that work, without knowing the engineering terms, and gets the numbers the firmware needs.
C1: Links tie joints together as a gear pair, belt, lead screw or rack and pinion (AS-2, Must).
C2: A motor drives a joint at a set speed, taken from the motor part (AS-2, Must).
C3: A gear pair starts from a ratio and a Fine, Medium or Coarse tooth size, with a printable minimum; module, pressure angle and backlash are available on request and explained (UF-12, Must).
C4: Creating a gear pair or belt drive also creates its joints and link (UF-10, Must).
C5: A belt's length, its cut length and its pulleys are worked out from the real pulley positions (EL-6, Must).
C6: A motor snaps to a rail end with a choice of belt side and an offset that can be dragged (UF-14, Should).
C7: Driving a gear adds the motor, the shaft bore and the mounting slots in one step (UF-15, Should).
C8: Steps per millimetre and per degree are worked out from the model (SRC-18#p27, Must).
AC1: A 3 : 1 Medium gear pair gives 20 and 60 teeth at module 1, 40 mm apart, with both revolute joints and the link already made (SRC-27#p14, step 13) (UC-1).
AC2: Turning the pinion 45° turns the table 15°, the mesh check finds no tooth collisions in a full turn, and 26.67 steps per degree is shown (SRC-27#p18, step 17) (UC-1).
AC3: The slider's belt drive shows 40 mm per motor turn, a 1,370 mm loop, 1,450 mm of open belt to buy, and 80 steps per mm at 1/16 microstepping (SRC-27#p13, step 12) (UC-2).
AC4: A ratio that does not fit between two fixed shafts offers the nearest ratios and other tooth sizes instead of failing (SRC-16#p16) (UC-1).
AC5: Driving the pinion adds a NEMA 17 under it, a 5 mm D bore and four slots of ±1.5 mm in line with the gears (SRC-27#p16, step 15) (UC-3).
AC6: Two lead screws of 8 mm pitch driven together move the gantry 8 mm per turn and show 400 steps per mm (SRC-22#p17, step 15) (UC-4).
