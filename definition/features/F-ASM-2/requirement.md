---
id: F-ASM-2
title: Joints
status: active
version: 0.12.4
rev: 1
page: FEAT.ASM
slot: features
order: 2
source: [SRC-15#p10, SRC-15#p17, SRC-15#p24, SRC-15#p29, SRC-16#p14, SRC-16#p15, SRC-18#p27, SRC-23#p15, SRC-24#p13, SRC-27#p12]
requires: [F-ASM-1, F-PRM-1]
hash: 2ea666c97c2c
pins: [definition@0.12.1]
refs: [UC-1, UC-2, UC-3]
---

G1: A member can say how a part is held or how it may move, usually by accepting a suggestion.
C1: Joints are fixed (also called fastened), slider, revolute, cylindrical, planar and ball (AS-2, Must).
C2: Dropping a library part near matching holes, shafts or faces proposes how to seat it, most likely first, always as a fixed joint; the member accepts or cycles, and makes a moving joint with the Joint tool (SRC-15#p10, SRC-16#p15, Must).
C3: Joints have limits that accept parameters and the part's own values (SRC-27#p12, step 11, Must).
C4: Parts that touch and have no joint are held by fixed joints added automatically (SRC-23#p15, step 14, Must).
C5: A part in the Model workspace offers Make it move, which starts a joint for that part (UF-17, Should).
C6: A part inserted with its mount shows the mount as its own step in the history, which can be edited or turned off (UF-77, Should).
AC1: The carriage slides along the rail, stops at 0 and at 500 mm with travel = 500, and stops at 700 mm after travel is changed to 700 (SRC-27#p12, step 11) (UC-1).
AC2: A NEMA 17 dropped on a bracket is proposed with its shaft on the hole axis and its flange on the face; accepting it joins the motor, and the next suggestion turns it by 90° (SRC-16#p15) (UC-2).
AC3: Each drawer slides from 0 to its slide's travel of 22 in, and the second and third drawers copy the first one's joint (SRC-23#p15, step 14) (UC-1).
AC4: Joints that contradict each other are reported by name, and no part jumps to a wrong place (UC-1).
AC5: The motor mount appears as its own step; turning it off closes the shaft hole and removes the clip while the motor stays (SRC-24#p13, step 12) (UC-3).
