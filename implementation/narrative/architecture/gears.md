---
title: Printed gears
---

# Printed gears

How HackCAD makes a pair of gears to print, puts a motor on one, and checks that the teeth run free, as the code is built (#109). It implements R-MOT-003 to R-MOT-005
in the panel DLG-MOTION-01 and in SCR-MOTION-02. The gears turn together by a link, as [Links and motors](assembly-links.md) describes.

## What a member can do

- **Make gears** in the toolbar of Assembly, a click on a flat face, and **OK**: two gears of 20 and 60 teeth stand on the part, turn on joints and drive each other. One Undo takes all of it away. **Gear pair** in the motion tools of Model goes to Assembly and opens the same panel.
- **Ratio** takes "3" or "3 : 1". Teeth are whole, so not every ratio is possible; the panel then says what was asked for and what it will be.
- **Fine, Medium and Coarse** choose how large the teeth are. The gap between the teeth comes from the printer. Module, pressure angle, backlash and tooth counts are under **More**.
- **Two shafts** instead of a face: the distance stays, and the panel offers what fits when the wish does not.
- **Drag the pinion round the large gear** while the panel is open. The distance stays the same.
- **Change it later:** **Change the gears** in the panel of the link opens the same panel again and changes the same two gears; joints, motor and holes stay and follow.
- **Drive a gear** puts a motor of the library under the gear: the bore gets its shaft with the flat, the part that carries it gets a hole for the boss and four long holes, so that the motor can be pushed until the teeth lie well.
- **Check mesh** looks at one full turn and says at which angle teeth overlap, and by how much, or where they lose each other.

## How the parts fit together

```mermaid
flowchart TD
  panel["GearPanel, GearPreview"] --> mode["GearMode"]
  mode -->|"gear_plan, beside the window"| views["gear_views"]
  mode -->|"add_gear_pair, edit_gear_pair, move_gear"| commands["gear_commands"]
  box["GearLinkBox, GearDrive"] -->|"drive_gear"| motors["gear_motors"]
  box -->|"mesh_check, beside the window"| views
  views --> commands
  commands -->|"which teeth"| choose["gear_teeth"]
  commands -->|"two parts, two joints, a link"| pairs["gear_pairs"]
  motors --> pairs
  pairs -->|"steps gear, gear_mount"| steps["model_gears"]
  steps --> shape["gear<br/><small>outline of the teeth</small>"]
  views --> meshcheck["gear_mesh<br/><small>a full turn</small>"]
  meshcheck --> shape
```

| File | What it does |
|---|---|
| `src/core/features/gear.h` | The outline of the teeth, the sizes that follow from it, the bore with its flat, the contact ratio |
| `src/core/features/gear_teeth.h` | The teeth for a ratio, with free or fixed shafts; what to offer; what a nozzle can print |
| `src/core/features/gear_mesh.h` | The check over a full turn |
| `src/core/eval/model_gears.h` | The steps `gear` and `gear_mount` of a part, and the backlash of the printer |
| `src/core/assembly/gear_pairs.h` | A pair at work: which parts and joints, how they stand, bringing teeth into gaps |
| `src/core/assembly/gear_commands.h`, `gear_motors.h`, `gear_views.h` | The commands and the views, listed in [Document](document.md) |
| `src/shell/gear_mode.h`, `gear_panel.h`, `gear_preview.h` | The tool, its panel and the picture of the pair with the mesh enlarged |
| `src/shell/gear_link_box.h`, `gear_drive.h` | What the panel of a link has for a pair of gears: the check and the motor |

**There is no record "gear pair" in the project.** A pair is a link of the kind Gear pair whose two joints turn parts that have a step `gear`. Moving, copying, deleting and undoing needed nothing new. The
large gear decides module, pressure angle and backlash; a change writes them to both.

## Which teeth

With free shafts the pinion begins at 20 teeth, where no foot is undercut, and goes up until the large gear has whole teeth. When no pinion up to 60 gives that, the smallest one within 0.005 of the ratio is taken, else the nearest.

| Asked | Teeth | Gives |
|---|---|---|
| 3 : 1 | 20 and 60 | 3 : 1, 40 mm apart at Medium |
| 2.5 : 1 | 20 and 50 | 2.5 : 1 |
| 3.14159 : 1 | 21 and 66 | 3.14286 : 1; the panel says both |

With fixed shafts the sum of the teeth is given by the distance: *teeth 1 + teeth 2 = 2 x distance / module*. If that is not whole, or the ratio cannot be met, the panel offers the two nearest ratios at this tooth size and every other tooth size that fits. It changes nothing by itself.

## The shape of a tooth

| | Rule | Source |
|---|---|---|
| Pitch diameter, distance | module x teeth; module x (teeth 1 + teeth 2) / 2 | KHK, [Calculation of gear dimensions](https://khkgears.net/new/gear_knowledge/gear_technical_reference/calculation_gear_dimensions.html), table 4.1, checked 2026-12-30 |
| Outer and root diameter | module x (teeth + 2); module x (teeth - 2.5) | the same |
| Base circle, where the curve begins | pitch diameter x cos(pressure angle) | the same |
| Tooth above and below the pitch line | 1.00 and 1.25 x module, so 0.25 x module stays free | KHK, [Involute gear profile](https://khkgears.net/new/gear_knowledge/gear_technical_reference/involute_gear_profile.html), after JIS B 1701-2:1999, checked 2026-12-30 |
| Rounding of the rack at its tip | 0.38 x module at 20°; less at steeper angles, so that the flank stays straight | the same; the reduction is our own |
| Undercut | below 17 teeth at 20° | the same |

- **Undercut is cut, not ignored.** A gear with 12 to 16 teeth gets the foot that the corner of the rack leaves when it rolls through. The panel says that these teeth carry less.
- **The curve is exact to 0.004 mm** on the flanks and 0.01 mm at the foot (R-MOT-004 C1 allows 0.01 mm).
- **Backlash** makes each tooth thinner by half of it at the pitch circle. It is the running clearance of the printer, at most half a module. While nobody types a number it follows the printer.
- **Names stay.** The two ends and the bore have names that do not depend on the number of teeth, so a sketch or joint on them survives another ratio.

## What a 0.4 mm nozzle prints

A nozzle of 0.4 mm lays a line about 0.45 mm wide, and a wall thinner than one line is left out (Prusa, [Modeling with 3D printing in mind](https://help.prusa3d.com/article/modeling-with-3d-printing-in-mind_164135), checked 2026-12-30).
The panel compares the tip of the narrower tooth with that line, for the nozzle of the chosen printer (0.4 mm without one), and says to pick a larger tooth size when it is less.
Fewer than 12 teeth are refused, because the source behind R-MOT-003 says that they print badly. No source was found for how small a module or how large a backlash should be; Fine, Medium, Coarse and the use of the running clearance are our own choice.

## The check of the mesh

Both outlines are turned together, the large gear once round, in steps of 1/20 of a tooth or less. In each position the points of the teeth near the contact are measured against the other gear: how deep they are in it, and how far apart the two are at the nearest place.
More than 0.01 mm of overlap is reported with its angle, and so is a position where the teeth are farther apart than the backlash and 0.05 mm. Teeth are alike, so a position that was seen before is not measured again. The check does not trust the sizes: it finds a wrong distance, a wrong ratio and teeth on teeth.
The answer carries a key made of what it looked at. When teeth, bore or distance change, the panel says that the check is out of date.

## The motor

A motor fits when its part in the library states `shaft`, `shaft_flat`, `shaft_length` and `boss`; all four built-in ones do ([sources](library.md)). The bore is the shaft with the press fit of the printer, with the flat at its measured depth.
The holes in the carrying part are the holes of the motor's own footprint, drawn out by 1.5 mm to each side along the line between the gears. They turn with that line when the pinion is moved.
A motor that would hit another part is refused with the name of the part, and one with too short a shaft with the length that is missing. The press fit between shaft and gear is listed as meant in the [check for interference](assembly-explode.md).

## Measured

| | Triangles |
|---|---|
| 20 teeth | about 4,800 |
| 200 teeth | about 30,000 |

The test holds each gear to 250 triangles a tooth at the fineness of the screen (`GearPair.GearsAreLightToDraw`). The foot of a tooth is made of arcs: free curves that bend tightly gave 700 to 1,100 triangles for a single face. Numbers are from one Mac. No picture rate was measured with gears, and results on Windows and Linux were not compared; the outline has no chance, no clock and no order by hash in it.

## Limits

- Spur gears with outer teeth only. No helical, inner or bevel gears, no worms, no cams (#113), no profile shift against undercut.
- 12 to 200 teeth, 1 : 1 to 10 : 1. A ratio such as 3.14 is exact with 50 and 157 teeth, which is a large pair.
- The sizes of a gear are numbers, not formulas.
- The gears stand on the part by joints, not on its face: when the part gets thicker, the gears stay where they were. Change the pair to bring them along.
- Deleting a motor leaves its holes; delete their step in History. A bought part cannot be cut, so it cannot carry a motor this way.
- A motor on the side of the gear needs a holder of its own. The list offers each motor in its first size.
- Dragging the pinion does not check again whether it runs into another part. Use [Interference](assembly-explode.md) or a [motion study](motion-studies.md).
- The flat on the shafts of NEMA 14 and 17 is drawn up to the pilot, because the seller gives its depth but not its length.
- Belts have [a page of their own](belts.md).
- Nothing was printed or tried by hand yet.

## Tests

| What | Where |
|---|---|
| Flanks against the formula of the involute, the foot against the path of the rack, closed outlines, undercut, the flat | `tests/core/gears/gear_shape_test.cpp` |
| Teeth for a ratio, offers for fixed shafts, tips against the nozzle, thousands of ratios | `tests/core/gears/gear_teeth_test.cpp` |
| 60 random pairs that run free, and overlap or lose contact when moved; a wrong ratio is found | `tests/core/gears/gear_mesh_test.cpp` |
| R-MOT-003 and R-MOT-004 through the commands, 40 random changes of one pair, the weight of the shapes | `tests/core/gears/gear_pair_test.cpp` |
| R-MOT-005, every motor of the library, out-of-date checks | `tests/core/gears/gear_motor_test.cpp` |
| The panel, the offers, dragging, changing, the motor | `tests/shell/assembly_gears_test.cpp` |
| The wording of DLG-MOTION-01 and SCR-MOTION-02 | `tests/shell/screens/dlg_gears.cpp`, `asm_links.cpp` |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | First version (#109) |
| 2 | 2026-12-30 | Belts are built (#110) |
| 3 | 2027-01-01 | Motion studies are built (#111) |
