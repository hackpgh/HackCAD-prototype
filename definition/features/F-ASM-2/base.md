---
id: F-ASM-2
title: Joints
status: active
version: 0.2.0
rev: 0
page: FEAT.ASM
slot: features
order: 2
source: [SRC-15#p10, SRC-15#p17, SRC-15#p24, SRC-15#p29, SRC-16#p14, SRC-16#p15, SRC-18#p27, SRC-23#p15, SRC-24#p13, SRC-27#p12]
requires: [F-ASM-1, F-PRM-1]
hash: b833cff58ef0
pins: [definition@0.12.1]
---

G1: A member can say how a part is held or how it may move, usually by accepting a suggestion.
C1: Joints are fixed (also called fastened), slider, revolute, cylindrical, planar and ball (AS-2, Must).
C2: Dropping a library part near matching holes, shafts or faces proposes the most likely joint, and the member accepts or cycles (SRC-15#p10, SRC-16#p15, Must).
C3: Joints have limits that accept parameters and the part's own values (SRC-27#p12, step 11, Must).
C4: Parts that touch and have no joint are held by fixed joints added automatically (SRC-23#p15, step 14, Must).
C5: A part in the Model workspace offers Make it move, which starts a joint for that part (UF-17, Should).
C6: A part inserted with its mount shows the mount as its own step in the history, which can be edited or turned off (UF-77, Should).
AC1: The carriage slides along the rail, stops at 0 and at 500 mm with travel = 500, and stops at 700 mm after travel is changed to 700 (SRC-27#p12, step 11) (UC-1).
AC2: A NEMA 17 dropped on a bracket is proposed with its shaft on the hole axis and its flange on the face; accepting it joins the motor, and the next suggestion turns it by 90° (SRC-16#p15) (UC-2).
AC3: Each drawer slides from 0 to its slide's travel of 22 in, and the second and third drawers copy the first one's joint (SRC-23#p15, step 14) (UC-1).
AC4: Joints that contradict each other are reported by name, and no part jumps to a wrong place (UC-1).
AC5: The motor mount appears as its own step; turning it off closes the shaft hole and removes the clip while the motor stays (SRC-24#p13, step 12) (UC-3).
<!-- file: prose.md -->
**Problem.** Members look for joints in the Model workspace and do not find them (SRC-27#p26). Parts inserted with a mount hide what was cut into the body (SRC-24#p26).

**Change.** Joints are suggested from the parts' own shafts, holes and faces. Make it move leads from the part to its joint, and whatever an inserted mount cuts is a visible step.

**What it covers.**

- Joints are fixed (also called fastened), slider, revolute, cylindrical, planar and ball (AS-2, Must).
- Dropping a library part near matching holes, shafts or faces proposes the most likely joint, and the member accepts or cycles (SRC-15#p10, SRC-16#p15, Must).
- Joints have limits that accept parameters and the part's own values (SRC-27#p12, step 11, Must).
- Parts that touch and have no joint are held by fixed joints added automatically (SRC-23#p15, step 14, Must).
- A part in the Model workspace offers Make it move, which starts a joint for that part (UF-17, Should).
- A part inserted with its mount shows the mount as its own step in the history, which can be edited or turned off (UF-77, Should).

**Done when.**

- The carriage slides along the rail, stops at 0 and at 500 mm with travel = 500, and stops at 700 mm after travel is changed to 700 (SRC-27#p12, step 11) (UC-1).
- A NEMA 17 dropped on a bracket is proposed with its shaft on the hole axis and its flange on the face; accepting it joins the motor, and the next suggestion turns it by 90° (SRC-16#p15) (UC-2).
- Each drawer slides from 0 to its slide's travel of 22 in, and the second and third drawers copy the first one's joint (SRC-23#p15, step 14) (UC-1).
- Joints that contradict each other are reported by name, and no part jumps to a wrong place (UC-1).
- The motor mount appears as its own step; turning it off closes the shaft hole and removes the clip while the motor stays (SRC-24#p13, step 12) (UC-3).
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Make a part move
---

**Actor:** Member with a part that should slide or turn.

**Precondition:** Both parts are in the assembly.

**Goal:** Allow one movement within limits.

**Outcome:** The part moves only as intended and stops at its limits.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Insert a component and join it
---

**Actor:** Member adding a bought part.

**Precondition:** The library has the part; the host has matching holes or faces.

**Goal:** Seat the part without entering numbers.

**Outcome:** The part is joined where it belongs, with any missing holes cut if the member chose that.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Review what a mount cut
---

**Actor:** Member who inserted a motor with its mount.

**Precondition:** The mount was made with the part.

**Goal:** See and change the holes and clip.

**Outcome:** The mount can be edited or turned off by itself.
