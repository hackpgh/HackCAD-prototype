**Problem.** Members look for joints in the Model workspace and do not find them (SRC-27#p26). Parts inserted with a mount hide what was cut into the body (SRC-24#p26).

**Change.** Joints are suggested from the parts' own shafts, holes and faces. Make it move leads from the part to its joint, and whatever an inserted mount cuts is a visible step.

**What it covers.**

- Joints are fixed (also called fastened), slider, revolute, cylindrical, planar and ball (AS-2, Must).
- Dropping a library part near matching holes, shafts or faces proposes how to seat it, most likely first, always as a fixed joint; the member accepts or cycles, and makes a moving joint with the Joint tool (SRC-15#p10, SRC-16#p15, Must).
- Joints have limits that accept parameters and the part's own values (SRC-27#p12, step 11, Must).
- Parts that touch and have no joint are held by fixed joints added automatically (SRC-23#p15, step 14, Must).
- A part in the Model workspace offers Make it move, which starts a joint for that part (UF-17, Should).
- A part inserted with its mount shows the mount as its own step in the history, which can be edited or turned off (UF-77, Should).

**Done when.**

- The carriage slides along the rail, stops at 0 and at 500 mm with travel = 500, and stops at 700 mm after travel is changed to 700 (SRC-27#p12, step 11) (UC-1).
- A NEMA 17 dropped on a bracket is proposed with its shaft on the hole axis and its flange on the face; accepting it joins the motor with a fixed joint, and the next suggestion turns it by 90° (SRC-16#p15) (UC-2).
- Each drawer slides from 0 to its slide's travel of 22 in, and the second and third drawers copy the first one's joint (SRC-23#p15, step 14) (UC-1).
- Joints that contradict each other are reported by name, and no part jumps to a wrong place (UC-1).
- The motor mount appears as its own step; turning it off closes the shaft hole and removes the clip while the motor stays (SRC-24#p13, step 12) (UC-3).
