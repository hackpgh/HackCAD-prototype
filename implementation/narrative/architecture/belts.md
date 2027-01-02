---
title: Belts and pulleys
---

# Belts and pulleys

How HackCAD lays a GT2 belt round its pulleys, works out the length to buy, and puts a motor at the end of a rail, as the code is built (#110). It implements R-MOT-006
and R-MOT-007 in the panel DLG-MOTION-02 and in SCR-MOTION-02. The belt drives by a link, as [Links and motors](assembly-links.md) describes.

## What a member can do

- **Put a motor at the end of a rail.** Drag a motor from the library or in the view of Assembly and let it go near the end of a rail or an extrusion: the panel **Motor at the end of the rail** opens. **Set beside a rail end…** in the menu of a motor in the tree opens it too. Choose **Belt side**, **Front** or **Back**, and drag the two dimensions or type them. **Add pulley GT2 20T** puts a pulley on the shaft, level with an idler that is there.
- **Lay a belt.** Choose **Links**, then **Belt drive**. Click the pulley of the motor, the idler and the part that the belt pulls. **OK** adds the belt clamp and the link in one step of Undo. The motor then moves the carriage.
- **Read what to buy.** The panel shows the length of the loop and the length to buy, how far the carriage goes for a turn of the motor, and the steps per mm for the firmware. **Print BOM** lists the belt under **Cables and belts**.
- **Use a closed loop.** The panel takes the stock length that needs the shortest move of the idler and says how far and which way. With **Idler slot ±** a loop that needs more is refused.
- **See what is wrong:** pulleys that are out of line, with **Line up pulleys**; a part in the way, in red and by name; fewer than six teeth in the belt.
- **Change it later** from the panel of the link. When the rail gets longer or a pulley moves, the belt, the lengths and the BOM follow.

## How it works

```mermaid
flowchart TD
  panels["BeltPanel, SnapPanel"] --> modes["BeltMode, SnapMode"]
  modes -->|"belt_plan, snap_plan"| core["belt_drive, rail_end"]
  modes -->|"add_belt_drive, snap_motor"| core
  core --> loop["belt_loop: arcs and straight runs"]
  core --> link["MotionLink, the link of the joints"]
  link --> list["parts_list: Cables and belts"]
```

- **The length** is that of the pitch line, on which the cords of the belt lie. A pulley with 20 teeth has a pitch circle of 20 × 2 mm around. The loop is the outside of all pulleys: straight runs that touch two circles, and the arcs between them. For two equal pulleys that is twice their distance and one turn.
- **An open belt** is bought with 5 % more, rounded up to the next 50 mm. A loop of 1,370 mm is 1,450 mm to buy.
- **The driven joint** is the slider that moves the clamped part. The clamp stands on the run of the belt that is nearest to the click, so the carriage goes the way of that run. A closed loop without a clamp turns the second pulley instead.
- **The link keeps** its pulleys, its clamp, and whether the belt is open or closed. It keeps no lengths: these are worked out whenever they are asked for.
- **A closed loop** is chosen by moving the idler along the line that tightens the belt until the loop has a stock length.
- **In line** means that the pulleys differ by at most 0.5 mm along their shafts and 0.5 degrees in direction.
- **A motor at a rail** is held by a joint to the end face of the rail, which is why it goes along when the rail gets longer. The first offsets are 32 mm out of the end and 64 mm from the middle of the rail; they grow until the motor and its pulley are 2 mm clear of the rail and of the wheels on it. Back is the same side at both ends.

### Where it is

| Files | What they do |
|---|---|
| `src/core/features/belt_loop.*` | The loop round the wheels, teeth in contact, the move for a length, the nearest stock length |
| `src/core/assembly/belt_drive.*`, `belt_commands.*`, `belt_views.*` | Pulleys in the assembly, the commands `add_belt_drive` and `edit_belt_drive`, the view `belt_plan` |
| `src/core/assembly/rail_end.*` | The ends of rails, the command `snap_motor`, the views `snap_plan` and `snap_ends` |
| `src/core/library/parts_list.cpp` | The belts in the BOM |
| `src/shell/belt_panel.*`, `belt_mode.*`, `snap_panel.*`, `snap_mode.*` | The panels, the picks and the preview |
| `data/library/gt2-belt-loop.json`, `gt2-belt-clamp.json`, `gt2-pulley.json` | Closed loops in 26 lengths, the clamp, pulleys with 16, 20, 40 and 60 teeth |

## Sources and best guesses

| What | Source |
|---|---|
| GT2 has a pitch of 2 mm | [RepRap wiki, Choosing Belts and Pulleys](https://reprap.org/wiki/Choosing_Belts_and_Pulleys), checked 2026-12-30 |
| Pulleys with 16, 20 and 40 teeth for 6 mm belts are sold | Gates 2GT pulleys at filastruder.com, checked 2026-12-30 |
| Lengths of closed loops, 6 mm wide | The lists of 3dprintingcanada.com, filastruder.com (Gates 2GT), dfh.fm, west3d.com and adafruit.com (product 1184), checked 2026-12-30. No shop has all of them |

Best guesses, which no maker's document confirms:

- The pitch line 0.254 mm above the teeth of the pulley and the belt 1.38 mm thick, as in the [library](library.md), and teeth 0.75 mm high. The pages of the makers could not be read. The length of the loop does not depend on them, only what the belt touches.
- The flanges of the pulleys with 40 and 60 teeth, and the widths and hubs of all.
- The fit of the belt clamp: its slot of 2.2 mm was not printed and tried.
- 5 % spare for the ends in the clamp and six teeth in contact come from R-MOT-006.

## Limits

- **Tension is not worked out.** The length is that of a belt that lies on its pulleys without stretch. How to set it by ear is in the topic "Twang test", which a hint on the idler end opens ([Guided mode](hints-and-coach.md#guided-mode)).
- Only GT2 belts of 6 mm. The belt goes round the outside of all wheels; an idler that presses on its back is not possible.
- The panel takes one idler. The command `add_belt_drive` takes several.
- The pulley of the motor has to be held by a joint that turns. The driven part has to move on a slider that goes along the belt, to 10 degrees; from 0.5 degrees the panel says so.
- An idler slot is not found in the parts; type how far it goes.
- A part in the way is told, not refused. It is checked where the parts stand, not over the whole travel; a [motion study](motion-studies.md) does that.
- The two M3 holes for the clamp have to be made by hand.
- The offsets of a motor are changed later by snapping it again. The panel opens when the motor is let go, not during the drag, and lists only parts that are directly in the open sub-assembly.
- A loop of 240 mm, which R-MOT-006 has as an example, was found in no shop's list; type its length if you have one.
- Nothing was built or tried by hand yet.

## Tests

| What | Where |
|---|---|
| Two and three pulleys by hand calculation, equal pulleys, random pulleys against a length measured along the way, stock lengths | `tests/core/belts/loop_test.cpp` |
| R-MOT-006 through the commands: clamp, link, undo, closed loops, slot, in line, in the way, contact, BOM | `tests/core/belts/belt_drive_test.cpp` |
| R-MOT-007, every rail of the library, a rail that gets longer | `tests/core/belts/rail_end_test.cpp` |
| The panels, the picks, the drag of the offsets | `tests/shell/assembly_belts_test.cpp` |
| The wording of DLG-MOTION-02 and SCR-MOTION-02 | `tests/shell/screens/dlg_belt.cpp`, `asm_links.cpp` |

## Revision history

| Version | Date | Change |
|---|---|---|
| 2 | 2027-01-01 | Motion studies are built (#111) |
| 1 | 2026-12-30 | First version (#110) |
| 2 | 2027-01-01 | The topic on the twang test (#140) |
