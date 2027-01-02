---
title: Height map for shallow cuts
---

# Height map for shallow cuts

How HackCAD measures a blank that is not flat and lets the isolation of a [circuit board](board-milling.md) follow it, as the code is built (#101). It implements R-CAM-037 on the screens DLG-CAM-06 and SCR-CAM-05.

Copper-clad board is never quite flat. A V-bit that is set for 0.1 mm cuts nothing where the board lies 0.1 mm low, and twice as deep where it lies 0.1 mm high. With a height map every cut goes as deep under the copper as it should, wherever the copper is.

!!! warning "Nobody has cut with it on a machine"
    Files and heights are checked by calculation only. Try it first on a scrap with a 0.2 mm shim under one corner, and compare the width of the lines.

## What a member can do

1. Simulate the job once and set X, Y and Z zero at the machine, Z on the spot that the dialog names. Mark the spot.
2. In the isolation, tick **Height map** and choose **Measure**. The picture shows the points over the blank: 5 × 3 to begin with, from 2 × 2 to 20 × 20.
3. Measure each point, by hand or with a probe, and enter what the machine shows.
4. Simulate again and post the G-code. While a point is missing there is no G-code.

**By hand** works on every machine. Touch the copper with a strip of paper under the bit or with a meter, in the same way as for the zero, and type the Z that the machine shows. Copper that is higher than the zero has a positive number, and copper that is lower a minus number, unless the Z axis of the machine is reversed; the dialog says which. The fields go from point to point with Enter. Heights can be typed faster than the program answers: each goes to the point that was shown when it was typed, and a refused one comes back to its field.

**Heights that are in doubt** have to be looked at. There is no G-code until you measure again or confirm them. HackCAD asks in five cases:

| Question | When | What it finds |
|---|---|---|
| Another unit | All points have a height, and some were entered in another unit than the machine's | Heights read in one unit and entered in the other |
| The height stands out | It differs by more than 0.3 mm from what the points around it suggest | One height in the wrong unit |
| A large step | Two neighbouring points differ by more than 0.5 mm | A part of the points in the wrong unit |
| The heights do not fit the zero | The surface is more than 0.3 mm from 0 at the zero of the job, where it is 0 by definition | All heights in the wrong unit, or all shifted |
| Far from the zero | All points have a height, and one without a question of its own is more than 0.6 mm from 0 | A wrong unit on a board that slopes evenly, where no point stands out |

Each question names the height with what was entered: −1.27 mm, entered as −0.05 in. The points are ringed.

- **The unit comes first**, once for the whole map and with an example: −0.05 in is −1.27 mm. If that is how you read them, choose **They were read in inches** (or **in mm** on a machine in inches).
- **Single points** follow, each with **Point 5 is right**.
- **The whole map** comes last. What does not fit the zero and what is far from it are one question, with **These heights are right**.

Who measures in inches on a machine in mm answers the unit once for each map. Any height that is changed, loaded or cleared takes all confirmations back.

The zero may lie outside the grid, and a long board may slope. So for each mm between the zero and the nearest place of the grid another 0.005 mm is allowed, up to 0.6 mm in all. The question then says how far away that place is.

**A point where the copper is cut away**, by holes or an outline that come before, cannot be measured: the bit would sink in. It is marked like one under a clamp, when it is nearer than the radius of the bit and 0.1 mm. Choose another number of columns or rows, or drill after the isolation. There is no probing file while a point is marked, and no G-code while a marked point has a height.

**With a probe** HackCAD writes a program that touches every point. It is offered only when the profile of the machine has a probe and a block for it. **No machine that comes with HackCAD has one**, because no controller was confirmed. The way by hand stays on offer next to it.

!!! danger "Set Z only at the one spot that is named"
    All heights count from the spot where Z was set for measuring: the zero of the job, such as *top, front-left corner*, at X0 Y0 or within 3 mm of it. Z may and must be set again after a bit change, but only there and in the same way. At another spot, where the copper is 0.1 mm higher, every cut is 0.1 mm too shallow. HackCAD cannot see where somebody sets Z.

The dialog, the probing file, the setup sheet, the notes at posting and the heading of the file name this spot. In the file it stands also beside every stop for another bit that comes before the isolation, as in a two-sided job that drills its pin holes first. On a machine that measures every bit by itself, those stops need no such line.

Can you not touch the spot? Do not take another one. Clear it, or choose another zero for the job and measure again. HackCAD refuses the map when a clamp stands on the spot, or when a cut before has taken it away. The zero belongs to the whole job: when any side has heights, the refusal asks for another zero on the top and never for one at the bottom of the blank, where no height counts. The spot has to be bare copper only if the probe sets Z; paper under the bit works on a blank margin too.

## What the numbers mean

| | |
|---|---|
| Zero | The top of the blank, as the setup says. With Z zero on the table there is no height map |
| Sign | Up is positive. The direction and the scale of the machine's Z axis are taken out of each reading |
| Unit | The member says whether readings are in mm or inches; it begins with the unit of the machine |
| Largest height | 1.5 mm up or down. More is taken for a mistake, and the point is named |
| Lowest and highest | In the notes at posting and in the heading of the file, in mm, and in inches too for a machine in inches |
| Place | In the coordinates of the setup, the same that the G-code uses |

A file of results has exactly three numbers in each line, X, Y and Z, separated by spaces, commas or semicolons. Every point of the grid has to be there once, at most 0.5 mm from its place. The order of the points does not matter, but that of the columns does: a heading with another order than X Y Z is refused, also one such as `Ypos Xpos Zpos`, and the refusal names the order that it found. The dialog names the setup and how the blank lies in it beside **Load results**.

## How a cut follows the surface

Between four points the height changes bilinearly. Each move is divided where it crosses from one cell into the next, and within a cell as often as it takes to stay within 0.004 mm of the surface; the requirement allows 0.01 mm. Arcs are divided in the same way; each piece stays an arc that rises or falls.

- **A little deeper than the copper.** With a map the depth has to be at least the thickness of the copper and 0.01 mm, because the cut may be that much too shallow between the points.
- **Only isolation** follows the map. Holes and the outline stay as they are.
- **Moves through the air** that end just over the blank go sideways over the highest point that was measured, so none runs into a raised place. Those at the safe height do not change.
- **Nothing is guessed beside the grid.** The grid covers all isolation cuts of the setup, and a cut outside it is refused.

## When heights stop counting

| What changed | What happens |
|---|---|
| Zero, blank, machine, side, clamps or pins, grid | The heights are dropped and the reason stands in the isolation |
| The board of the project | [Update job](board-milling.md#a-board-drawn-in-hackcad) drops them |
| Units, direction or scale of the machine, or the place of the blank | The heights are refused until they are cleared and measured again |
| The file of the project holds a map that cannot be read, such as a misspelt key | The map stays on without heights, says so, and there is no G-code |
| The heights were saved by a build from before the questions about the unit | They cannot be read, as above, and have to be measured again |
| The isolation goes beyond the grid, as after another number of passes | The G-code is refused |

Each setup has heights of its own. A board that is turned over is measured again: its X or Y is mirrored, and it lies on its other face. A results file that is loaded into the wrong side is refused when its places do not fit. When both grids are the same, HackCAD refuses a file whose heights are exactly those of the other side. A file that was never loaded on its own side cannot be recognised. For this reason the setup is in the name of the probing file, and the dialog says which side has to lie up and how the blank was turned.

Heights are sent together with the number of columns and rows that the dialog showed. When the grid was changed meanwhile, as by Undo in the main window, they are refused with both grids named, and nothing is taken. The same holds for results and for a confirmation.

Undo brings heights back only together with the exact state of the job for which they were measured.

## The probing program

It starts with units, absolute distance and work offset, rises to the safe height, and for each point goes sideways at that height, probes down and rises again. It has no spindle command and ends with the bit up. `G38.2` ends with an error when nothing was touched on the way to 3 mm below zero, so the program stops there. The bit may stand in the board then: raise it by hand before anything else moves, and do not resume the file.

The block `probe` of a [G-code template](g-code.md#templates) may hold the line `G38.2 Z{probe_depth} F{probe_feed}`, with `G90`, `G94` and `G4` beside it, and nothing else. `G38.3` is refused, because it goes on when nothing was touched. HackCAD reads each probing file back with a reader of its own before it is given out. A machine whose setup is not finished gets none.

Sources, both checked on 2027-01-01: [LinuxCNC, G38.n](https://linuxcnc.org/docs/stable/html/gcode/g-code.html#gcode:g38), and [Grbl v1.1 Interface](https://github.com/gnea/grbl/wiki/Grbl-v1.1-Interface), alarm 5.

## How a wrong file is kept back

1. The simulation cuts a blank that is as uneven as it was measured, and checks the copper and the rapid moves against it.
2. The posted text is [read back](g-code.md#what-keeps-a-job-from-being-posted) and compared with the simulated way.
3. Every cut of the isolation in that text is compared once more with the measured surface.

A dry run follows the surface too, at its height in the air.

## How the parts fit together

```mermaid
flowchart TD
  hand["Typed readings"] --> map
  results["Results of a probe<br/><small>X, Y, Z in each line</small>"] --> map
  probe["probe_file<br/><small>G38.2, read back</small>"] -.-> results
  map["HeightMap of a setup<br/><small>and what it was measured for</small>"] --> levelling["levelling_of<br/><small>the surface, or why not</small>"]
  levelling --> isolation["Isolation that follows it"] --> post["G-code, read back"]
  levelling --> blank["Uneven blank of the simulation"] --> post
```

| File | What it does |
|---|---|
| `src/core/cam/surface_map.h` | The surface between the points, and a path that follows it |
| `src/core/cam/height_map.h` | The heights of a setup, for what they count, reading results, refusals |
| `src/core/cam/height_doubt.h` | Which heights are in doubt: beside others, as a step, at the zero, far from it, and in another unit |
| `src/core/cam/height_spot.h` | The words for the one spot where Z is set, and whether it can be touched |
| `src/core/cam/cut_before.h` | What was cut away before the isolation, and how near a point may lie to it |
| `src/core/cam/probe_file.h` | The probing program and its reader |
| `src/core/cam/height_commands.h` | The commands `change_height_map`, `set_heights`, `load_heights` and the view `height_map` |
| `src/shell/height_dialog.h`, `height_grid.h` | The dialog and the picture of the points |
| `src/shell/height_choice.h`, `height_work.h` | The part in the isolation panel, and what joins it to the dialog |

## Known limits

- **Never tried on a machine**, neither by hand nor with a probe.
- **No machine is set up for a probe.** The block has to be written into the file of the machine with a text editor.
- **Z set at another spot, or a moved blank,** cannot be seen. HackCAD can only name the spot.
- **A wrong sign** is not always noticed. On the whole map it cannot be seen: a board that is hollow looks like one that is raised. On a part of the points it can pass too; on very uneven boards that made an error of up to 1.1 mm in calculated trials. The dialog says that lower copper is a minus number.
- **Not every wrong height is noticed.** In the unit of the machine, an error is taken without a question when it makes the board look flatter than it is. In calculated trials with the 5 × 3 grid, that was up to 0.4 mm at a single point, 0.7 mm in a whole row or column, and about 1 mm when all heights were shifted alike. With only 2 or 3 points in a direction it was up to 0.6 mm at a point, 0.8 mm in a row or column, and about 1 mm in all. The largest errors need a board that is uneven by several tenths of a millimetre itself. Look at the lowest and highest height, which stand in the notes and in the file. In a grid of 2 × 2 nothing tells which one is wrong, so all four are asked about.
- **Heights read in inches and left on mm** are 25 times too small on a machine in mm, and nothing asks about them: the cut is nearly flat, as without a map. Look at the numbers in the picture. The other way round, mm that are left on inches, is refused or asked about.
- **The limits of the questions,** 0.3 mm, 0.5 mm, 0.005 mm for each mm, and 0.6 mm both there and far from the zero, are values of our own.
- **A project file changed by hand** in which the key `heightMap` got quite another name, such as `surface`, is read as a job without a height map, like any unknown key. A misspelt `heightMap` is recognised.
- **A bow between two points** is not known: between them the height is estimated. Take more points for a board that is warped.
- **Result files of controllers** are not read as they are. Those of LinuxCNC have nine numbers in a line, and Grbl answers with `[PRB:…]`; only lines of three numbers are taken.
- **Probing is slow.** It goes down from the safe height at 50 mm/min, an assumed value, so each point takes some 15 s or more.
- **The probing program has no dry run.** In the air it stops at the first point, because nothing is touched.
- **The limits** of 1.5 mm, 0.5 mm and 3 mm are assumed by the requirement.
- **Engraving and V-carving** do not follow a map.

## Tests

| Test | What it checks |
|---|---|
| `height_map_test.cpp` | Equal depth on a tilted and a twisted board, moves through the air, files in mm and inches with reversed and scaled Z, the dry run, the check of the file, the uneven blank |
| `height_refusals_test.cpp` | Wrong results with the point, cuts beyond the grid, missing points, what drops the heights, the sides, damaged projects |
| `height_safety_test.cpp` | The one spot for Z in every text and at every stop, heights that stand out, points that are cut away, the order of the columns, maps that cannot be read, the least depth |
| `height_questions_test.cpp` | All or some heights in inches, an even slope in inches, heights in mm on a machine in inches, heights far from the zero, an answer given twice, every height too high or too low, a zero outside the grid, a board with an honest slope that is not asked about, confirmations taken back, heights for another grid, heights where the copper is cut away, a zero that two sides share |
| `probe_file_test.cpp` | Which machine gets a program, its moves, a probe that touches nothing, damaged programs |
| `project_board_update_test.cpp` | Heights after a change of the board |
| `viewport_board_milling_test.cpp` | The dialog with keys, a height that cannot be right, one that stands out, heights that do not fit the zero, heights typed faster than the answer, a grid that changes while the dialog is closed or by Undo, loaded results, the steps of the setup sheet |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2027-01-01 | The page (#101) |
| 2 | 2027-01-01 | One named spot for Z instead of a zero that must not be set again, heights that stand out, points that are cut away, the least depth (#101) |
| 3 | 2027-01-01 | Questions about the zero and about steps, heights that belong to one grid, no G-code with a height where the copper is cut away (#101) |
| 4 | 2027-01-01 | Questions about heights in another unit and far from the zero, and what remains unnoticed as measured (#101) |
