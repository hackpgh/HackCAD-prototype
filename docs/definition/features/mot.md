---
title: "Features: Mechanisms and motion"
def_version: 0.2.0
status: draft
updated: 2026-12-14
page_id: FEAT.MOT
---

# Features: Mechanisms and motion

### F-MOT-1 — Gear, belt, lead screw and rack links; drive

**Requires:** F-ASM-2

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

**F-MOT-1.UC-1 — Make a gear pair**

**Actor:** Member who needs a speed reduction.

**Precondition:** A face or two shafts to place the gears on.

**Goal:** Get two gears that mesh at a ratio.

**Outcome:** Two linked gears turn together at the ratio and pass a mesh check.

**F-MOT-1.UC-2 — Lay out a belt drive**

**Actor:** Member moving a carriage with a motor.

**Precondition:** A motor pulley, an idler and a sliding part exist.

**Goal:** Connect the motor to the slide.

**Outcome:** The belt is sized, clamped and linked, with its cut length and steps per mm known.

**F-MOT-1.UC-3 — Drive a gear with a motor**

**Actor:** Member with a gear pair.

**Precondition:** The pinion has a part to mount the motor on.

**Goal:** Add a motor that can be adjusted.

**Outcome:** The motor, bore and adjustment slots are in place.

**F-MOT-1.UC-4 — Link a lead screw or rack**

**Actor:** Member building a machine axis.

**Precondition:** A screw and nut, or a pinion and rack, and a slider exist.

**Goal:** Turn rotation into travel.

**Outcome:** The slide moves by the pitch for each turn and stops at its limits.

### F-MOT-2 — Drag-to-test and motion studies

**Requires:** F-MOT-1, F-ASM-3

**Problem.** Each joint can work alone while the combination collides. Keyframes are unfamiliar to most members (SRC-27#p26), and a plot that is separate from the model is hard to read (SRC-24#p26).

**Change.** One click tests the full travel. Studies play the mechanism, plot it, and tie the plot to the model, with clashes and tight clearances reported by name.

**What it covers.**

- Free joints can be dragged by hand, and linked parts follow (AS-4, Should).
- A study runs one cycle of the input, or chosen joints over time, and plots any joint value (AS-4, TU-7, Should).
- A scrubber under the plot moves the model to that moment (UF-75, Should).
- One action tests every joint to both limits, then all together (UF-19, Should).
- Collisions are checked throughout, including reference envelopes, and small clearances are reported (TU-7, Should; SRC-27#p22, step 21).
- A study can be run again after a parameter changes (TU-7, Should).
- Buttons can be checked when pressed, not only at rest (UF-65, Could).

**Done when.**

- Testing full travel runs the slide from 0 to 500 mm, the pan from -45° to 45°, then both together, reports no collisions, and warns that the camera comes within 12 mm of the idler end (SRC-27#p22, step 21) (UC-1).
- One motor turn plots a 43° flap; after the rocker is shortened to 15 mm and the study run again it plots 51° (SRC-24#p18, step 17) (UC-2).
- Moving the scrubber moves the model to the same moment as the plot's cursor (SRC-24#p18, step 17) (UC-2).
- A mechanism that hits something stops at the first contact, names both parts and gives the time (SRC-16#p17) (UC-1).
- Pressing a button in the check moves its cap by its travel and reports whether it binds or fails to reach the switch (UC-3).

**F-MOT-2.UC-1 — Test the full travel**

**Actor:** Member with a moving assembly.

**Precondition:** At least one joint has limits.

**Goal:** Find collisions anywhere in the travel.

**Outcome:** Clashes and tight clearances are listed with where they happen.

**F-MOT-2.UC-2 — Tune a motion**

**Actor:** Member adjusting a linkage.

**Precondition:** A driven joint exists.

**Goal:** See the effect of a length on the motion.

**Outcome:** The plot shows the new motion after each change.

**F-MOT-2.UC-3 — Check a button press**

**Actor:** Member designing a case with buttons.

**Precondition:** A cap sits over a switch.

**Goal:** Know that the button works when pressed.

**Outcome:** The press reaches the switch without binding.

### F-MOT-3 — Linkages and mechanism mirroring

**Requires:** F-MOT-2, F-SKT-2

**Problem.** It is hard to know which lengths make a crank turn fully (SRC-24#p26). Mirroring parts and joints together is easy to get half right (SRC-24#p26).

**Change.** The linkage is named as it is typed, lengths can be suggested from the swing the member wants, and one action makes the bars or mirrors the whole mechanism.

**What it covers.**

- A linkage is sketched as bars and pivots, with its type and swing angle named as lengths are typed (TU-6, Should; UF-73, Must if linkages ship).
- Lengths can be suggested for a target swing angle (UF-73, Must if linkages ship).
- A linkage sketch becomes printable bars with pin holes on separate layers (TU-6, Should).
- One action mirrors a mechanism's bodies, joints and drive, with a shared input by default (UF-74, Must if linkages ship).
- Cams, bevel gears and worm gears can be generated (MX-6, Should).

**Done when.**

- Lengths 6, 30, 18 and 28 mm are named Crank-rocker, crank turns fully, rocker swings 43° (SRC-24#p14, step 13) (UC-1).
- Lengths that cannot close or whose crank cannot turn are said to be so while they are typed (UC-1).
- Asking for a 51° swing proposes a 15 mm rocker for the same crank, coupler and ground (UC-1).
- Making links with thickness 3, width 6 and 2 mm pins gives three bodies on separate layers with holes at the pivots (SRC-24#p15, step 14) (UC-2).
- Mirroring the wing mechanism gives two wings on one motor, and a change to the first appears in the second (SRC-24#p17, step 16) (UC-3).
- A cam, a bevel pair and a worm pair each turn with their driven part at the stated motion or ratio (UC-4).

**Note.** Linkages and Make links are the fifth item to be cut if time runs short; the toaster would then use a library crank kit (SRC-29#p9).

**F-MOT-3.UC-1 — Design a four-bar linkage**

**Actor:** Member who wants something to rock or flap.

**Precondition:** A sketch on a face.

**Goal:** Find lengths that give the motion.

**Outcome:** The type and swing are known before any part is made.

**F-MOT-3.UC-2 — Turn the linkage into parts**

**Actor:** Member with a checked linkage.

**Precondition:** The linkage sketch is complete.

**Goal:** Get printable bars.

**Outcome:** Bars with pin holes exist and pass over each other.

**F-MOT-3.UC-3 — Copy a mechanism to the other side**

**Actor:** Member with one working side.

**Precondition:** A mechanism with joints and a drive.

**Goal:** Get a matching side.

**Outcome:** Both sides move together from one input.

**F-MOT-3.UC-4 — Use a cam, bevel or worm**

**Actor:** Member building a less common drive.

**Precondition:** A shaft or face to place it on.

**Goal:** Get a generated pair that moves correctly.

**Outcome:** The pair is placed, joined and linked.

### F-MOT-4 — Spring and lift hardware check

**Requires:** F-MOT-1

**Problem.** A lift mechanism is bought, not built, and the wrong spring range makes a table top fly up or drop. Members cannot judge a panel's weight by eye (SRC-26#p13).

**Change.** The weight comes from the model's volume and material and is shown against the mechanism's range as the design changes, with a suggestion when it does not suit.

**What it covers.**

- A mechanism with a spring range shows the moving part's weight against it, live, as green, amber or red (UF-47, Must).
- When the weight is outside the range, a model that suits it is suggested (UF-47, Must).
- The effect on the part is stated in plain words (SRC-26#p13, step 12, Must).

**Done when.**

- A 10.2 lb panel on a mechanism rated 14 to 22 lb shows amber, says that it would rise a little on its own, and suggests the light-duty mechanism (SRC-26#p13, step 12) (UC-1).
- Making the panel heavier until it weighs 14 lb turns the result green without reopening anything (UC-1).
- A panel heavier than the range shows red and says that it may fall (UC-1).
- A part with no material says that its weight is unknown and shows no colour (UC-1).

**F-MOT-4.UC-1 — Choose a lift mechanism**

**Actor:** Member building a lift-top table.

**Precondition:** The moving part has a material.

**Goal:** Know whether the spring suits the weight.

**Outcome:** The member sees the match and, if it is poor, a model that suits.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.2.0 | 2026-12-14 | Page created |
