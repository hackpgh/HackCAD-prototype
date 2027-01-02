---
title: Motion studies
---

# Motion studies

How HackCAD moves a mechanism to test it, draws how its joints go, and looks for parts that hit each other on the way, as the code is built (#111). It implements
R-MOT-008, R-MOT-009 and R-MOT-010 on the screen SCR-MOTION-01, on the [joints](assembly-joints.md) and the [links and motors](assembly-links.md) of an assembly.

## What a member can do

**Motion** in the toolbar of Assembly opens the panel. A quick test is kept with the project and runs at once:

| Quick test | What moves |
|---|---|
| Test full travel | Each joint with limits from its lowest to its highest value and back, one after another, then all together. A turn without limits goes once round; a slider without limits is left out and named |
| One turn of motor | One full turn of a joint with a motor, at the speed of the motor |
| Press buttons | Each button cap over a switch, along the axis of the switch and as far as its button goes |
| Custom | The joints in a table, evenly from one typed value to the next |

- **Play**, the speeds from 0.25x to 4x and the **scrubber** show any moment in the model. Up to six curves, picked under **Plot**, show a joint each, with lowest, highest and range.
- **After a change** the result turns grey and says that it is out of date; **Run again** works it out anew, and the curve from before stays beside it, dashed.
- **Collisions** are looked for after the movement is worked out, beside the window. The movement stops at the first contact and names both parts, the time and the values of the joints; **Show all collisions**
  goes on to the end. Parts that come close are listed with their distance. A click on a row goes to its moment.
- **Nothing in the project moves.** Only the picture does. After a study, Stop, Esc, an undo or closing, all joints stand where they stood, and Undo has no step for the movement.
- While a study stands at its start, a part can be dragged by hand with all that is linked to it. That is one undo step.

## How the parts fit together

```mermaid
flowchart TD
  panel["MotionPanel, MotionCard<br/><small>tests, results, curves, scrubber</small>"] --> mode["MotionMode<br/><small>draws a moment</small>"]
  mode --> player["MotionPlayer<br/><small>the time that is shown</small>"]
  mode --> studies["MotionStudies<br/><small>results, out of date, Stop</small>"]
  studies -->|"add_study, edit_study, delete_studies"| commands["study_commands"]
  studies -->|"motion_study, then motion_collisions; button_presses; all beside the window"| views["study_views"]
  views --> run["study_run<br/><small>what moves, how far</small>"]
  run --> stage["study_stage<br/><small>a copy of the joints</small>"]
  stage --> solver["solver<br/><small>the same as for a drag</small>"]
  views --> collisions["study_collisions, button_press"]
  collisions --> moving["study_moving<br/><small>places between two moments</small>"]
  collisions --> meetings["meetings<br/><small>what two bodies share; also for Interference</small>"]
```

| File | What it does |
|---|---|
| `src/core/assembly/motion_study.h` | What the project keeps of a study: what was asked, never a result |
| `src/core/assembly/study_commands.h`, `study_views.h` | The commands and the views, listed in [Document](document.md) |
| `src/core/assembly/study_run.h`, `study_stage.h` | Move the joints on a copy, and keep where all stood at each moment and where a movement ended |
| `src/core/assembly/study_moving.h` | Where a body is between two moments, and how far one moves against another |
| `src/core/assembly/study_collisions.h` | Contacts, close passes, and what was not checked |
| `src/core/assembly/meetings.h` | How far two bodies are apart or what they share; the check [Interference](assembly-explode.md) asks the same |
| `src/core/assembly/button_press.h` | Presses each switch through the cap over it |
| `src/shell/motion_mode.h`, `motion_studies.h`, `motion_player.h`, `motion_run.h` | The mode, the results, the clock and the results as the window reads them |
| `src/shell/motion_panel.h`, `motion_card.h`, `motion_graph.h`, `motion_table.h` | The panel, the card with the curves and the scrubber, and the table of a custom study |

## How a movement is worked out

The solver that follows a drag also moves a study, one value after another: at most 2 degrees, 2 mm or 0.1 s from one moment to the next. Joints that a link ties together run once, through their driver, and a closed loop is moved
through one of its joints. A screen shows at most about 1,500 of the moments of a long study and fills in between; the checks use all of them.

**A mechanism can end early:** at the limit of a joint, at a dead centre, or where a loop cannot be closed. The movement then ends at the last place where everything fitted, the panel says which joint stops and at which
value, and no curve goes on past it.

**A study runs on a copy** of the joints and bodies. Stop is asked for between two moments, and a stopped run gives nothing at all, so a half result cannot be taken for a whole one.

## When a result counts

Each result carries a key, made of everything that it came from: the parts, the joints, links and motors, and what the study asks. The window compares it with the key of the project after every change. When they differ, the
result is out of date, also after an undo; when an undo brings back what was there, the result counts again. Results are never stored. A project that is opened again says that its studies have not been run yet.

## How collisions are found

Looking only at the moments would miss a thin part that is passed through between two of them. So the check goes on along the movement in steps of its own, and the length of a step follows from the **fastest point** of the two parts:

- While two parts are far apart, it goes on as far as that point needs at least to cross the gap.
- When they are close, a step is at most 1 mm of that point, or half the thickness of the thinner part (at least 0.1 mm). R-MOT-009 asks for 2 mm.
- The first contact is then narrowed down to 0.05 mm or 0.05 degrees, and the time and the values are those of that place.

**"No collisions" is said only when every pair was looked at, over the whole time.** Otherwise the line says what is missing:

| What happened | What the panel says |
|---|---|
| The check is switched off, runs, was stopped, or failed | Not checked, with the reason |
| The body of a part could not be used | Nothing was hit as far as it was checked, and the part is listed as not checked |
| Two parts overlap before anything moves | They are listed, and that they were not followed |
| Parts are joined, or their gears, rack or screw work on each other | They are left out, and the notes say that parts connected by a joint are not compared |

Press buttons answers for each switch: the cap reaches it, falls short by so many mm, or binds on a part. It says "not checked" when nobody stated how far the button goes, when the switch is a shape without a button, when no cap is
within 10 mm over it, or when the cap is a grounded part.

## Measured

Time from a moment asked for to the model and the cursor drawn there, 1920 x 1080, on an Apple M5 Pro with macOS 27.3, RelWithDebInfo, beside other builds (`motion_scrubbing_test`, run alone; the limit is 33 ms for 95 of 100):

| Assembly | Usual | Longest |
|---|---|---|
| The desk lamp of the test cases | 8.3 ms | 26.3 ms |
| A carriage on a belt | 8.3 ms | 16.8 ms |
| Both, drawn without a window | 1.7 ms | 3.5 ms |

The 8.3 ms is the pace of the screen. Large assemblies, the minimum hardware, Windows and Linux were not measured.

## Limits

- **A part that only grazes another** by less than the step above, at most 1 mm deep and between two looks, can be missed.
- **Joined parts are not compared with each other**, nor are parts that overlap at the start followed. A hinge that hits its own bracket is not found.
- **All together** in Test full travel tests the joints at their lowest and then at their highest values. Other combinations need a custom study.
- **A custom study** begins at its first values, and the way there is not tested. Its table takes numbers, no formulas.
- **Press buttons** takes the button to be over the middle of the switch. It does not look at the housing of the switch, does not notice that a cap is fastened by a joint, and calls it reached when only a part of the cap touches.
  The 10 mm are our own value. Of the switches in the library only the tactile button states its travel: 0.35 mm, with a tolerance of 0.2 mm, from the data sheet of the
  [E-Switch TL1150](https://configured-product-images.s3.amazonaws.com/Datasheets/TL1150.pdf) (checked 2027-01-01). Another button of the same size can differ.
- No forces, strength, friction, speed-up or play. A motor turns at one speed.
- The bend of a cable chain is not checked. There is no video export, and studies cannot be renamed in the window.
- The model follows the scrubber only while the result counts; of one that is out of date only the curves are left.
- Only one earlier curve is kept, and only until the project is closed.
- In a very low window with very large letters the curves are left out; the values and the scrubber stay.
- Nothing was tried by hand yet, and no mechanism was built to compare.

## Tests

| What | Where |
|---|---|
| R-MOT-008 TC-1, TC-2, TC-4, TC-5 and R-MOT-010 TC-1 to TC-3 in the core: a motor, limits, a loop, a custom study, stop, opening again | `tests/core/motion/study_test.cpp`, `button_press_test.cpp` |
| R-MOT-009 TC-1 to TC-4; a thin plate between two moments, a thin pin at the fast end of an arm, a check that is stopped, a part that could not be checked | `tests/core/motion/collisions_test.cpp` |
| The views | `tests/core/motion/study_views_test.cpp` |
| Random studies among random changes | `tests/core/walks/studies.h` |
| The window: run, scrub, play, out of date, undo, close, open again, stop, drag, table, keyboard | `tests/shell/assembly_motion_test.cpp` |
| R-MOT-008 TC-3, the time of a moment | `tests/shell/motion_scrubbing_test.cpp`, which runs alone |
| The wording of SCR-MOTION-01 | `tests/shell/screens/motion_study.cpp` |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2027-01-01 | First version (#111) |
