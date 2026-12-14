**Problem.** Module, pressure angle and backlash are unfamiliar, gears had to be made in one place and linked in another, and typing motor positions before anything exists does not work (SRC-27#p25, SRC-27#p26).

**Change.** Members choose a ratio and a plain tooth size, or click two pulleys. HackCAD works out the geometry, creates the moving joints at the same time, and shows the numbers for the firmware.

**What it covers.**

- Links tie joints together as a gear pair, belt, lead screw or rack and pinion (AS-2, Must).
- A motor drives a joint at a set speed, taken from the motor part (AS-2, Must).
- A gear pair starts from a ratio and a Fine, Medium or Coarse tooth size, with a printable minimum; module, pressure angle and backlash are available on request and explained (UF-12, Must).
- Creating a gear pair or belt drive also creates its joints and link (UF-10, Must).
- A belt's length, its cut length and its pulleys are worked out from the real pulley positions (EL-6, Must).
- A motor snaps to a rail end with a choice of belt side and an offset that can be dragged (UF-14, Should).
- Driving a gear adds the motor, the shaft bore and the mounting slots in one step (UF-15, Should).
- Steps per millimetre and per degree are worked out from the model (SRC-18#p27, Must).

**Done when.**

- A 3 : 1 Medium gear pair gives 20 and 60 teeth at module 1, 40 mm apart, with both revolute joints and the link already made (SRC-27#p14, step 13) (UC-1).
- Turning the pinion 45° turns the table 15°, the mesh check finds no tooth collisions in a full turn, and 26.67 steps per degree is shown (SRC-27#p18, step 17) (UC-1).
- The slider's belt drive shows 40 mm per motor turn, a 1,370 mm loop, 1,450 mm of open belt to buy, and 80 steps per mm at 1/16 microstepping (SRC-27#p13, step 12) (UC-2).
- A ratio that does not fit between two fixed shafts offers the nearest ratios and other tooth sizes instead of failing (SRC-16#p16) (UC-1).
- Driving the pinion adds a NEMA 17 under it, a 5 mm D bore and four slots of ±1.5 mm in line with the gears (SRC-27#p16, step 15) (UC-3).
- Two lead screws of 8 mm pitch driven together move the gantry 8 mm per turn and show 400 steps per mm (SRC-22#p17, step 15) (UC-4).
