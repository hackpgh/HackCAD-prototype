---
title: Setting up a machine
---

# Setting up a machine

How a member tells HackCAD what a CNC machine can do, and proves it with a test that cuts nothing, as the code is built (#97).
It implements R-CAM-029 and R-CAM-030 on the screen DLG-CAM-04, and keeps the machine as M-CAM-1. The result decides whether
[G-code](g-code.md) can be written for the machine; the machine itself is described with the [machining jobs](machining-jobs.md#machines).

!!! danger "The test moves a real machine"
    HackCAD writes a file and does not control the machine. The test has not run on a machine yet.
    Take the bit out, leave the spindle or router switched off, and stay at the machine with the stop within reach.

## What a member can do

- **New machine**, at the end of the machine list in Job setup, opens the wizard. **Finish setup** below the list opens it at the first value that is missing; **Change setup** opens a ready machine.
- **Six steps** ask for name and start, travel with units and feeds, spindle, bit changes and probe, the air-cut test, and show the result.
- **A new machine** starts empty or as a copy of another one. A copy has no travel, no turned or corrected axes and no air-cut test, because these are true only of one machine. The commands for a bit change are copied, and the wizard says so: they may hold positions of the other machine, and the air-cut test does not test them.
- **A travel is never suggested.** The step says how to measure it. Beside each length and feed stands the value in the other unit, so that a mix-up of inches and mm is seen.
- **Bits** are changed during the job, with one file for each setup, or there is one file for each bit. This is the setting to change when a machine cannot set Z while it waits at a stop.
- **Circuit boards**, on the step of the bit changes, marks the machine that mills them. [Mill this board](board-milling.md) takes it without asking when it is the only one. The mark is shared with the profile; a copy does not take it over.
- **Hole for a jumper wire** and **Ring around it**, on the same step, are the drill and pad of new [jumpers](promote-and-jumpers.md). Empty fields mean 0.9 mm and 2 mm.
- **Closing** keeps what was entered. A machine that is not ready can plan and simulate, but nothing can be posted for it.
- **Save to space library** gives a ready machine to every member, with name and date. Every version before stays in the folder `machines-earlier`. When the space has another version than the one that yours was made from, the wizard shows it and asks before it replaces that.

## What each value says about itself

The profile notes where a value comes from, and the wizard shows it under the field.

| Note | Meaning |
|---|---|
| Published value, not measured on this machine | It comes from a maker or a shop, with source and date. All values of the Shapeoko 3 XL that ship with HackCAD are such values |
| Typed in as measured | A member typed the travel |
| Typed in | A member typed or chose another value. HackCAD does not know whether it was checked |

To type the same value again changes nothing, and does not make a published value a measured one.

The Shapeoko 3 XL is ready as it ships, without an air-cut test. The last step then says "Nobody has run an air-cut test on this machine with HackCAD yet."
Until a test is confirmed, the post dialog, the question before cutting for real, the setup sheet and the heading of every file say that nobody has checked its directions, units and lengths on the machine itself.
As soon as a member changes something that the test proves, or reports a test that went wrong, the machine is no longer ready.

## The air-cut test

| Part | What the machine does | What the member does at the stop |
|---|---|---|
| 1 | Up, right and back by 1 mm each, at 10 mm/min or less, standing still for 5 seconds after each | **Stop 1.** Goes on only if each went the right way, about 1 mm, and stood still |
| 2 | Up, right and back by 4 mm each, at 60 mm/min or less | **Stop 2.** Ends the test if one axis is more than 6 mm from the zero. Reads the height of Z |
| 3 | Up by 20 mm | **Stop 3.** Reads the height again. If it is 20 mm higher, lays a board with paper under the pen, 15 mm below its tip |
| 4 | Over the front-left corner, down by 15 mm, a square of 50 mm, a circle of 50 mm in it, up by 15 mm | Nothing: it does not stop here. The square is measured after the end of the file |

The heading of the file and the wizard tell these moves in this order; a test compares both with the moves in the file. The file is made by the same writer as the files of a job, read back by the same reader, and not written when the two differ.

- **The spindle is never started**, also when the profile lets the G-code start it. A start block that would start it is refused.
- **All moves are feed moves**, with at most 500 mm/min or less if the machine is slower.
- **A stop is an M0.** The machine stands still until somebody presses resume, so nothing starts while a hand is near the spindle. The line at the stop says where it goes next. A controller that does not hold there would not hold for a bit change either, and the wizard says not to cut with files from HackCAD on it.
- **The waits show a controller that does not wait.** Some read the 5 seconds as 5 milliseconds. Then the axes follow each other without a pause, and the member stops the machine.
- **The reader checks the stops.** A file that lacks a stop, a wait or a slow move, or that moves between a stop and its resume, is not saved.
- **A pen in place of the bit draws the square.** At the start nothing lies under it. The paper comes at stop 3, because the pen goes lowest only after that. The position on the screen of the controller proves nothing.
- **Shapes are drawn 10 mm above zero**, and no point is more than 30 mm to the side of it. Only the rise at the start is lower.
- **The free room is measured** from the tip of the pen, whatever the profile has as the travel: a travel that was typed wrong would give a wrong starting place. File and wizard ask for 60 mm each way along X and Y, 45 mm up and 30 mm down. With less than 30 mm in any direction, the test must not run.
- **Every test has a number**, in the name of the file (`<machine>-AIRCUT-<number>`) and in its first line. The wizard asks for the one in the first line of the file on the controller, and takes only the last one: an older file would turn or correct an axis twice. Older test files in the folder are named, and not deleted.
- **It is refused** when travel, feeds or units are missing, or when the travel is below 60 mm in X, Y or Z. Commands for a bit change are not needed for it.

How much too far may a machine go before it leaves the free room? The tests run the file on simulated machines:

| Free room | Until stop 1 | Until stop 2 | To the end |
|---|---|---|---|
| The least: 30 mm in every direction | 30 times | 6 times | 1.2 times, which is the limit of 6 mm at stop 2 |
| Recommended: 60 mm each way, 45 mm up, 30 mm down | 30 times | 6 times | 2.4 times along X and Y, 1.8 times up, 1.2 times down for a Z that runs backwards, also when nobody stops it |

The numbers hold for an axis that runs backwards too. The worst case at the start is a Z that runs backwards on a controller that also takes mm for inches: it goes down 25.4 mm with the first move, in 6 seconds or more, then stands still for 5 seconds, in which somebody must stop it. So 30 mm must be free below as well.

Directions are asked by where the bit goes over the work. On a machine whose table moves, the table goes the other way, and the wizard says so.

What the member saw leads to one of these. It can be reported for every saved test, also on a machine that is ready:

| Answer | What HackCAD does |
|---|---|
| An axis moved the wrong way | Turns the axis round and asks for a new test. The sizes can be left out, as the machine was stopped |
| A side or the way of Z is off by more than 0.5 mm, up to 5% | Corrects the scale of the axis by right / measured length and asks for a new test |
| A length is off by more than 5%, or the machine went much too far and was stopped | Corrects no scale, says that the units are probably wrong, and goes back to them. It names the usual cause: the steps per millimeter in the settings of the controller. The file states its units itself, so that other units in HackCAD seldom help |
| The circle was not round | Says where to look on the machine and asks for a new test |
| Everything was right in one test | Confirms the test |

A test counts only for the values it was written with. A change of travel, units, directions, scales or the start block asks for a new one.

Z is measured over 20 mm, between stop 2 and stop 3. A ruler reads to about half a millimeter, so a smaller difference is not corrected: that could make a right axis wrong.
The confirmation says what can remain: a cut 20 mm deep can be 0.5 mm too deep or too shallow.

### When a test goes wrong

- **A shared machine is stopped for everybody.** The machine in the space library gets a new version that is not ready, with who reported what and when, such as "X went the wrong way". Its other values stay, because the corrected ones are not proved yet; they are in the member's own copy until a good test, and can then be shared.
- **Own versions of a shared machine are stopped too.** A member who changed the machine has a version that hides the one in the space. The failure counts for it all the same, whatever its values: it is the same machine. It is ready again when a test confirms it that the member saved after HackCAD showed the failure. A repaired version in the space does not help the own one, and neither does a test file from before.
- **The member who reports is told who is left:** those who have HackCAD open now, who made a new machine from this one, or who have files for it already.
- **A newer version of somebody else is left alone.** Then, or when the shared folder cannot be written, the wizard says that the others are not warned and why, and asks the member to tell them.
- **A result that cannot be saved** still counts: HackCAD treats the machine as not ready until it is closed or the result is saved, and says that the old values are back after that.
- **A test that was saved and never reported** is said on the test step, when posting, in the files and on the setup sheet.

!!! note "Air-cut test and dry run are two things"
    The **air-cut test** is of a machine: does it move the right way and the right distance? The **[dry run](g-code.md#when-a-dry-run-is-due-again)** is of a job, high above the blank.
    A machine whose values changed asks for a dry run again, also after a new air-cut test.

## How the parts fit together

```mermaid
flowchart LR
  panel["Job setup"] --> desk["MachineDesk"] --> dialog["MachineSetupDialog<br/><small>six steps</small>"]
  dialog --> request["hc_set_up_machine"]
  request --> setup["machine_setup<br/><small>values, what is missing</small>"]
  request --> air["air_cut<br/><small>test and report</small>"]
  request --> store["machine_store<br/><small>member and space</small>"]
  air --> writer["writer and reader<br/><small>of Post G-code</small>"]
```

| File | What it does |
|---|---|
| `src/core/cam/machine_setup.h` | Empty machine, copy, limits of a value, what is missing at which step, differences |
| `src/core/cam/air_cut.h` | The test file and what follows from a report |
| `src/core/cam/machine_store.h` | Keeps a machine for the member, or shares it with version and history, and warns the space of a failed test |
| `src/core/cam/held_back.h` | Machines whose bad result could not be saved, as long as the program runs |
| `src/core/hc_machines.cpp` | The C function for one request of the wizard; the schema has `machine_setup_request` and `machine_setup` |
| `src/shell/machine_setup.h`, `machine_desk.h` | Asks the core beside the window; opens the wizard |
| `src/shell/machine_setup_dialog.h`, `air_cut_page.h`, `setup_field.h` | The wizard, its test step and its fields |

The core decides what is missing and what a value may be. The dialog only shows its answer.

## Known limits

- **Not tried on a machine.** Neither the test nor its corrections have run on one.
- **Not in the wizard:** acceleration, tapping, and the G-code template. The commands for a bit change are written with a text editor into the file of the machine; "How staff set them up" says where it is and what to write.
- **Lengths are only as good as the measuring:** 0.5 mm in 50 mm for X and Y, and 0.5 mm in 20 mm for Z. One reading that is off by more can correct a right axis or confirm a wrong one.
- **Files posted before a failed test** are not named as ones not to be run. The machine cannot be posted for, but the old files are still in their folders.
- **Less than 60 mm of travel in Z:** there is no test for such a machine, and many small desktop mills are like that. A machine that the wizard makes cannot become ready without the test.
- **Another computer** learns of a failed test when it reads the space library again. Without a connection to the space, an own version stays ready there.
- **HackCAD believes the report.** It cannot see whether the test ran, or whether a number was read off the file and never measured.
- **The bit-change commands** are not tested by the test.
- **What Carbide Motion does** at a stop and with `G91.1` is not asked for. A member who finds that Z cannot be set at a stop chooses One file per bit.
- **To bring back an earlier version** of a shared machine, its file is copied by hand from `machines-earlier`.
- **Two members who share at the same moment** wait for each other through a lock in the space's folder. A service that copies folders between computers knows nothing of that lock; then both versions can be there, and the service decides which one is in use.
- **The wizard opens only from Job setup**, not from Settings.
- **The limits** (10 to 5000 mm, 1 to 50000 mm/min, 5%, 0.5 mm, 500 mm/min), and those of the first moves and Z (1 mm, 5 s, 4 mm, 60 mm/min, 6 mm, 0.5 mm), are assumed by the requirements.

## Tests

| Test | What it checks |
|---|---|
| `machine_setup_test.cpp` (core) | Copy, limits, units, order of what is missing, sharing with version and history |
| `air_cut_test.cpp` | The file with the separate controller of the tests, refusals, corrections, a reversed axis with a circle that still runs the right way, a machine that was stopped, the number of the test, a ready machine that fails a later one |
| `tried_machine.h` | A simulated machine with wrong values: up to 30 times too far, mm taken for inches, an axis backwards. The tests run the file on it and look where it really goes, and it tells the moves in words for the check of heading and wizard |
| `machine_setup_test.cpp` (shell) | The wizard from Job setup: opening at the first gap, keeping what was typed, a test with a wrong axis and its repeat, back to the units, sharing, every step at its top after the one before was scrolled |

What only a person can check stands in TC-M1 of R-CAM-030: the Shapeoko set up as if it were unknown, with a second person at the emergency stop.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-31 | The page (#97) |
| 2 | 2026-12-31 | After a safety review (#97): short slow first moves, measured free room, Z is measured, numbers of tests, a later test can fail a ready machine, an untested machine says so, what a copy takes along, versions in the space |
| 3 | 2026-12-31 | After a second safety review (#97): stops instead of waits, a middle move, the largest errors that stay in the free room, Z over 20 mm, failed tests of shared machines, results that cannot be saved, tests that nobody reported |
| 4 | 2026-12-31 | After a third safety review (#97): 30 mm free in every direction, paper under the pen at stop 3, a failed test also stops the own versions of other members, steps open at their top |
| 5 | 2026-12-31 | The mark for circuit boards (#125) |
| 6 | 2027-01-01 | Hole and ring of jumpers (#129) |
