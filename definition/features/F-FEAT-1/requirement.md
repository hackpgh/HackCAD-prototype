---
id: F-FEAT-1
title: Push-pull, extrude, revolve, sweep, loft
status: active
version: 0.7.1
rev: 3
page: FEAT.FEAT
slot: features
order: 1
source: [SRC-15#p8, SRC-15#p10, SRC-15#p16, SRC-15#p25, SRC-15#p40, SRC-16#p12, SRC-18#p8, SRC-18#p23, SRC-18#p24, SRC-18#p33, SRC-19#p13, SRC-20#p9, SRC-24#p5, SRC-24#p10, SRC-26#p7, SRC-27#p10]
requires: [F-SKT-1]
hash: 74ee106a5e3b
refs: [F-FEAT-2, F-SKT-1, F-SKT-2, UC-1, UC-2]
pins: [definition@0.11.1]
---

G1: A member turns a flat shape into a solid, or pushes a face of a solid, in one direct action that stays editable.
C1: A closed region can be extruded by a distance, up to a face, to both sides equally or by two distances, with an optional taper and an offset start (Must, FT-1).
C2: A closed profile can be revolved around an axis, swept along a path, or lofted to another profile (Must, FT-1).
C3: Each of these can make a new body, join a body, cut from it, or keep only the overlap.
C4: A face can be pushed or pulled directly; this is recorded as a step with a value that can become a parameter.
C5: When identical regions exist beside the picked one, HackCAD offers to take them too (Should, UF-30).
C6: A swept shape can follow a curved face.
AC1: Extruding the 90 × 60 mm footprint by body_h = 70 gives a 90 × 60 × 70 mm block with its rounded vertical edges (UC-1) (SRC-24#p5, step 4).
AC2: Pushing the two matching slots 3/8 in into the board cuts both in one step, and 3/8 in of material remains under them (UC-1) (SRC-20#p9, step 7).
AC3: The camera carriage extruded 6 mm with a 2 mm offset start floats 2 mm above the rail as its own body (UC-1) (SRC-27#p10, step 9).
AC4: Extruding the case 26 mm with a 3° taper gives sides that lean in (UC-1) (SRC-19#p13, step 10).
AC5: Revolving the half profile of a leg and keeping only what lies inside the square blank gives a leg with a square top and a turned foot (UC-2) (SRC-26#p7, step 6).
AC6: Sweeping a Ø2 circle along the swoosh on the toaster's front with "follow the face" gives a bead that stays on the surface round the rounded corner (UC-2) (SRC-24#p10, step 9).
AC7: A round profile lofted to a square one on another plane gives one closed solid (UC-2) (SRC-18#p23).
AC8: Changing the distance, the profile or the axis afterwards changes the solid; nothing has to be drawn again (UC-1).
AC9: A revolve takes an angle from 0.01° to 360° (360° by default) and, by default, the sketch's only construction line as its axis, and otherwise a line of the sketch, the sketch's own x or y, or an axis of the origin that lies in the sketch's plane; a profile that crosses the axis is shown red and cannot be added, and the reason is given (UC-2).
AC10: A sweep with no region picked uses a round profile of 10 mm diameter, and a path that bends tighter than the profile allows is refused with its reason, as are a loft whose profiles lie on one plane and a sweep or loft that cannot be built (UC-2).
N1: Sketching the profile is F-SKT-1 and F-SKT-2. The live preview of all these tools is F-FEAT-2.
N2: As built, an edge of a body cannot yet be the axis or path (the axes of the origin and of the sketch can be the axis), and the panel has no controls yet for following a face or for guide curves (C6, AC6): these are still to be built.
