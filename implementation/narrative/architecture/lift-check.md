---
title: Lift mechanisms and their springs
---

# Lift mechanisms and their springs

How HackCAD weighs what a lift mechanism carries and compares it with the range of its springs, as the code is built (#114). It implements R-MOT-015 in the panel
DLG-MOTION-06 and in the joints list of SCR-ASM-01. What is lifted is worked out from the [joints](assembly-joints.md) and the [positioning rules](assembly-positions.md) as they are.

!!! warning "The two mechanisms of the library are examples"
    Their sizes and their ranges, 14 to 22 lb and 8 to 14 lb for a pair, are made up. No range of a maker could be confirmed on 2027-01-01. Use the range that the maker of your mechanism
    states. The weight is calculated, and what will stand on the panel is not counted. Keep your hands clear when you try the lift for the first time.

## What a member can do

- **Insert a mechanism.** Two **Lift-top mechanisms** are on the shelf Hardware. One part is one mechanism, and the range is stated for a pair: insert two, join the plate of each to the frame and its upper face to the panel.
- **Read the result.** The panel **Lift mechanism** opens when a mechanism is inserted in Assembly and no other panel is in use. **Lift mechanism…** in the menu of a mechanism in the tree opens it too. It shows the weight against the range, and says what that means: **Good match** in green, **Too light** in amber, **Too heavy** or **Much too light** in red.
- **See what was counted:** each part with its weight and material, and under **Good to know** what was left out.
- **Type a weight** under **Type a weight** for a part that was put on the scales, or that has no material. 0 takes it from the material again.
- **Take a better mechanism** with one click. All mechanisms that lift the same part are replaced in one step of Undo, and the joints stay.
- **Be warned later.** While a result is not green, a line above the joints says so, such as "Too light · range 14 to 22 lb". A click opens the panel.

## How it works

```mermaid
flowchart TD
  joints["Joints and positioning rules"] --> group["lifts_of: what is lifted, what is the frame"]
  group --> check["lift_checks: weight against range"]
  weight["weight_of: volume x density, or typed"] --> check
  library["Library part: its spring"] --> check
  check -->|"read beside the window"| checks["LiftChecks"]
  checks --> panel["LiftPanel"]
  checks --> list["Joints of the assembly"]
  panel -->|"swap_mechanisms, set_weight"| joints
```

- **What is lifted** is what is joined to the face `panel` of a mechanism, with all that is fixed to it by joints or rules, in sub-assemblies and copies too. What hangs on it by a joint that moves is lifted as well. What is joined to the rest of the mechanism is the frame.
- **The weight** of a part is its volume times the density of its stock or filament. A material with a range of densities gives a lowest and a highest weight.
- **A typed weight** holds until the shape or the material of the part changes. Then the panel asks for it again.
- **The limits** are those of R-MOT-015: green in the range and at its ends, amber down to half of its lower end, red otherwise.
- **The suggestion** has the same kind, is stated for the same number, has the weight in its range and the middle of that range nearest to the weight. Where its holes have another pattern, the new mechanisms stand in the old place without joints, and the panel says to place and join them again.

### When there is no colour

A green that is wrong can drop a panel on a hand, so there is a result only when it is sure. There is none, and the panel says why, when

- a lifted part has no material or no density, is missing, is rolled back in its history, or changed after it was weighed;
- a bought part on the panel is only shown as a reference;
- the number of mechanisms is not the one that the range is stated for, or a whole multiple of it, or two different ones lift the same part;
- the lowest and the highest weight give different results;
- a part touches the lifted one and is not joined, or also hangs on the frame, by a hinge for example;
- a mechanism is not held by the frame, or the panel is fixed to the frame too;
- the parts are being rebuilt, could not be rebuilt, or have not been weighed since. Nothing of the old result stays in view.

Your own bodies that are shown as a reference, such as a laptop to try the size, are not counted. The panel names them. Hidden parts count.

### Where it is

| Files | What they do |
|---|---|
| `src/core/assembly/lift_group.*` | What each set of mechanisms lifts, and why that may be unclear |
| `src/core/assembly/part_weight.*` | What a part weighs, the command `set_weight` |
| `src/core/assembly/lift_check.*`, `lift_views.*` | The result, the suggestion, the view `lift_checks` |
| `src/core/assembly/lift_commands.*` | The command `swap_mechanisms` |
| `src/core/library/spring.*` | The range, pieces, pattern and mounting rules of a library part |
| `src/core/stock/density.*` | Densities with their sources |
| `src/shell/lift_checks.*`, `lift_panel.*`, `lift_mode.*` | Reading beside the window, the panel, and when it opens |
| `data/library/lift-top-mechanism.json`, `lift-top-mechanism-light.json` | The two examples |

## Sources and best guesses

All checked on 2027-01-01, in kg/m³. For woods it is the average dried weight; a board can differ.

| Material | Density | Source |
|---|---|---|
| Walnut, Maple, Cherry | 610, 705, 560 | The Wood Database: [black walnut](https://www.wood-database.com/black-walnut/), [hard maple](https://www.wood-database.com/hard-maple/), [black cherry](https://www.wood-database.com/black-cherry/) |
| Oak | 700 to 755 | The Wood Database: [red oak](https://www.wood-database.com/red-oak/), [white oak](https://www.wood-database.com/white-oak/) |
| Softwood | 370 to 570 | The Wood Database: western red cedar 370, eastern white pine 400, white spruce 425, Douglas-fir 510, loblolly pine 570 |
| Plywood, Birch plywood | 460 to 680, 680 | [Wikipedia, Plywood](https://en.wikipedia.org/wiki/Plywood) |
| MDF, Hardboard | 600 to 800, 800 to 1,040 | Wikipedia, [MDF](https://en.wikipedia.org/wiki/Medium-density_fibreboard) and [Hardboard](https://en.wikipedia.org/wiki/Hardboard) |
| Aluminium 6061-T6, 6063-T52 | 2,700, 2,690 | Wikipedia, [6061](https://en.wikipedia.org/wiki/6061_aluminium_alloy) and [6063](https://en.wikipedia.org/wiki/6063_aluminium_alloy); pure aluminium is 2,699 in the [table of NIST](https://physics.nist.gov/PhysRefData/XrayMassCoef/tab1.html) |
| Steels, Stainless 304 | 7,750 to 8,050, 7,900 | Wikipedia, [Steel](https://en.wikipedia.org/wiki/Steel) and [304](https://en.wikipedia.org/wiki/SAE_304_stainless_steel) |
| Brasses | 8,400 to 8,730 | [Wikipedia, Brass](https://en.wikipedia.org/wiki/Brass) |
| PLA, PETG, ABS, ASA and other filaments | as for the [grams of a print](print-colours.md) | That page |

- **Not confirmed, so left out:** Aluminium 6060 and a stock that is only called "Metal". Such a part is "weight unknown" until a weight is typed.
- **Assumed** in R-MOT-015: half of the lower end as the limit between amber and red.
- **Made up:** both mechanisms, with their sizes, holes, ranges and mounting rules, after the coffee table of the tutorial.

## Limits

- What will stand on the panel, screws, glue and finish are not in the weight.
- A mechanism is one rigid part. Its arms do not swing, so the panel does not follow their path, and the check says nothing about clearance on the way.
- Only the weight is compared. How far the weight is from the hinge, and how the springs pull along the way, are not worked out.
- A printed part has a range too: from its shell with a little inside to solid, because the filling is chosen when it is sliced.
- The range of your own mechanism cannot be typed in the panel. A part file in your library folder can carry it, under `spring`.
- No weight was compared with a scale, and nothing was tried by hand yet.

## Tests

| What | Where |
|---|---|
| R-MOT-015 TC-1, TC-2, TC-3, TC-5 to TC-7; one of a pair, two kinds, loose parts, hinges, rules, copies, sub-assemblies, references, a part from a linked sketch; the swap | `tests/core/lift/lift_check_test.cpp` |
| TC-4, the warning in the joints list, typed weights, when the panel opens | `tests/shell/assembly_lift_test.cpp` |
| The wording of DLG-MOTION-06 | `tests/shell/screens/dlg_lift.cpp` |
| The commands in random order, there and back | `tests/core/walks/lifts.h` |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2027-01-01 | First version (#114) |
