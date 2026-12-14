---
id: F-FEAT-1
title: Push-pull, extrude, revolve, sweep, loft
status: active
version: 0.2.0
rev: 0
page: FEAT.FEAT
slot: features
order: 1
source: [SRC-15#p8, SRC-15#p10, SRC-15#p16, SRC-15#p25, SRC-15#p40, SRC-16#p12, SRC-18#p8, SRC-18#p23, SRC-18#p24, SRC-18#p33, SRC-19#p13, SRC-20#p9, SRC-24#p5, SRC-24#p10, SRC-26#p7, SRC-27#p10]
hash: 3aa4eca99200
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
N1: Sketching the profile is F-SKT-1 and F-SKT-2. The live preview of all these tools is F-FEAT-2.
<!-- file: prose.md -->
**Problem.** Members want the directness of SketchUp and Shapr3D, where a face is simply pulled, together with exact sizes that can be changed later.

**Change.** A closed region or a face is pushed, pulled, revolved, swept or lofted, by dragging or by typing. The result makes a new body, joins, cuts, or keeps the overlap. Every action becomes a step in the history whose numbers can be changed or named. If the same shape exists twice, such as two T-track slots, HackCAD offers to do both at once.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Push a shape or a face into a solid
---

**Actor:** any member.

**Precondition:** a closed region or a solid face exists.

**Goal:** get a solid, a pocket or a thicker part of an exact size.

**Outcome:** the solid changes as intended and the action is a step that can be edited.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Make a turned, swept or blended shape
---

**Actor:** a member making a leg, a trim or an adapter.

**Precondition:** a profile exists, with an axis, a path or a second profile.

**Goal:** make a shape that a straight extrude cannot.

**Outcome:** a solid follows the profile, and changes when the profile does.
