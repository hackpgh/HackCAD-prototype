---
title: G-code for the machine
---

# G-code for the machine

How HackCAD writes the files that a CNC machine runs, what keeps it from writing them, and how each file is checked, as the code is built (#96).
It implements R-CAM-023 to R-CAM-028 on the screens DLG-CAM-03 and SCR-CAM-04 and is the part A-CAM-3 of the architecture. It takes the job from the
[machining jobs](machining-jobs.md) and its moves from the [simulation](toolpath-simulation.md).

!!! danger "A file from HackCAD can still hurt somebody"
    HackCAD compares the file with the simulation. It does not know how the blank lies and is held, where zero was set, whether the right bit is in the spindle, or whether the profile fits the machine.
    No file has run on a machine yet. Stay at the machine for the whole run, with the stop within reach, and begin with a dry run.

## What a member can do

- **Post G-code** opens a dialog. It lists the files, or every reason why there are none, each with a button that goes to the place to fix it. The window stays usable.
- **Dry run** is on until the member has confirmed one on this machine. All heights are raised so that the bit only cuts air, and no command starts the spindle.
- **Save files** proposes the `cnc` folder of the space. A file that is there already is replaced only after a question.
- **The dry run went well** appears once dry-run files were saved. After it is ticked, dry run is off by default, until something in the machine's profile changes that changes what a file does.
- **Setup sheet** prints a page for the machine: files, blank, zero, steps, bits, times, the room that the job needs around zero, and what to check first. The job of a [circuit board](board-milling.md) adds a box about the flat blank, the dust and the test with a meter.
- When the job changes afterwards, its [list](machining-jobs.md) says that the posted files no longer match.
- **Files of an earlier post** that this one does not replace are named, before and after saving. Those that no longer match are named as not to be run. HackCAD never deletes them.

## How the parts fit together

```mermaid
flowchart TD
  document["Document<br/><small>job and machine</small>"] --> program["program<br/><small>all moves, also between the cuts</small>"]
  simulation["last simulation<br/><small>key, moves, findings</small>"] --> rules["reasons_against"]
  program --> rules
  rules -->|"any reason"| blocked["blocked<br/><small>no file is touched</small>"]
  rules -->|"none"| course["gcode_course<br/><small>what each file has to do</small>"]
  course --> writer["gcode_writer"] --> reader["gcode_reader<br/><small>reads the text as a controller does</small>"]
  template["template of the machine"] --> writer
  reader -->|"differs"| blocked
  reader --> files["post_files<br/><small>all files or none</small>"]
  files --> sheet["SetupSheet"]
```

| File | What it does |
|---|---|
| `src/core/cam/post_rules.h` | Everything that stands in the way of a job, all at once |
| `src/core/cam/touch_off.h` | Whether the place where Z is set by hand is still there at a bit change |
| `src/core/cam/gcode_template.h` | The blocks of a machine: which commands and places they may have, and filling them in |
| `src/core/cam/gcode_course.h` | Files, stops and heights, before any text is written |
| `src/core/cam/gcode_writer.h`, `gcode_header.h` | The text, and the comments on top of it |
| `src/core/cam/gcode_reader.h` | Reads the text back and compares it with the simulated moves. It shares no code with the writer |
| `src/core/cam/post.h`, `post_files.h` | The whole way, and saving |
| `src/core/hc_post.cpp` | The C functions `hc_take_post`, `hc_run_post` and `hc_free_post`. None has a way to leave out a check |
| `src/shell/cam_post.h`, `post_desk.h` | Runs it beside the window, remembers what was posted and confirmed |
| `src/shell/post_dialog.h`, `post_report.h` | The dialog |
| `src/shell/posted_files.h` | What was posted of a job, and which of it is still there |
| `src/shell/setup_sheet.h` | The pages, for the preview and the printer |

## What keeps a job from being posted

Every request checks the job anew; nothing switches a check off. All reasons are named together.

| Code | When |
|---|---|
| `no_simulation`, `old_simulation` | The job was not simulated to its end, or something changed since: part, blank, bit, speeds, clamps, machine |
| `finding` | The simulation of any setup holds a problem |
| `operation`, `empty_setup` | An operation has no bit or no path, or a setup has nothing to cut |
| `number` | A feed or a speed is not above zero, or above what the machine can |
| `thickness` | How thick the blank is at a cut [is not certain](toolpaths.md#what-the-setups-before-leave) |
| `pins`, `grip` | A pin check failed, or nobody confirmed what holds the blank |
| `placement`, `z_travel` | The job does not fit into the machine, or not under the spindle with the way up above the clamps |
| `zero_cut_away` | Z has to be set by hand where the wood is gone by then |
| `tap_reversal` | A thread, on a machine whose G-code cannot turn the spindle back |
| `machine_missing`, `machine_not_ready`, `template` | The profile is gone, has gaps, or has commands that cannot be used |
| `height_map` | A [height map](height-map.md) is on and a point is missing, a question about its heights is open, a height was measured where the copper is cut away before, its heights do not count any more, Z cannot be set at the zero, or an isolation leaves its grid |
| `read_back` | The text does not do what the simulation showed. That is a mistake in HackCAD |

An operation that is switched off is not in the files, and the dialog says so. The job is always posted with all its setups.

## How a file moves

- **Units, absolute distance, plane, feed per minute and work offset** come first, then a move straight up to the safe height: 10 mm above the highest point of blank and clamps.
- **Sideways at full speed** only at that height. **Down at full speed** to 2 mm above the blank as it came, then with the plunge feed.
- **The spindle** gets 3 s to start or stop before anything else happens.
- **The end** is up, spindle off, `M2`. No file moves to a home position or changes a tool length.
- **Numbers** have a point as decimal sign in every language of the system, three decimals in mm and four in inches.
- **Arcs** stay arcs. They turn the other way round when one axis is reversed, and become short lines when the axes have different scales.
- **Centres of arcs** count from the start of the arc. For Grbl the file says so with `G91.1`, at the start and after each bit change, right before `G90`. For `generic` it says nothing, as not every controller has the command.
- **The scale of an axis** is a factor: what the file says is the wanted way times the scale. An axis that goes only 98 mm when it is told to go 100 mm needs 100/98, and a way of 92 mm is then written as 93.878.
- **Names of files** differ for certain: setups with the same name get a number, and nothing is saved when two names differ only in upper and lower case.

!!! warning "A generic controller has to count arc centres from their start"
    One that counts them from the zero of the work would cut wrong arcs from a `generic` file, or refuse it. Watch the first arc in the dry run.

A **dry run** makes the same moves with the same feeds, higher up. It stops at the same places for a bit change.

## Bit changes

The profile says how. With `setup` there is one file per setup: up, spindle off, 3 s, and then exactly the block of the machine. After it, everything is stated again, because somebody may have moved the machine.
With `bit` there is one file for each bit, numbered in the order in which they run.

When an isolation that follows a [height map](height-map.md) comes later in the file, a comment before the stop names the one spot where Z may be set.

A router that is switched by hand, as on the Shapeoko 3 XL, gets a stop (`M0`) with a comment wherever it has to be switched on or off.

!!! warning "Setting Z at a stop is not confirmed for the Shapeoko"
    At `M0` Grbl holds and takes no jogging. Whether Z can be moved and set there depends on the program that sends the file, and no page of Carbide 3D was found that says what theirs does.
    Try it in the dry run. If it does not work, choose **One file per bit** in the [setup of the machine](machine-setup.md).

## Templates

A template is data: seven blocks at most, with named places such as `{safe_height}`. The checks refuse an unknown block or place, a change of units, a lasting `G91`, sideways moves outside of a bit change, and lines that are too long.

| Controller | Commands that it may have |
|---|---|
| `generic` | `G0 G1 G2 G3 G4 G17 G20 G21 G54 G90 G94 M0 M2 M3 M5` |
| `grbl` | Those, `G91.1` and the others of Grbl 1.1. No `M6`, no drilling cycles; `M7` is left out because not every Grbl has it |

A profile can list more commands that its controller or sender knows, but only from a list of those whose effect HackCAD knows: beside the two rows above these are `G43 G64 G92.2 G92.3 G97 G98 G99 M6 M7`.
Everything else is refused, because it could start the spindle: `M13`, `M14`, macros and calls of other programs, also written as `M013` or `m13`. `M3` and `M4` may stand only in the blocks that start the spindle. The reader of the finished file checks the same again, so that a dry run cannot have one either.

 `!`, `~` and `?` are refused everywhere, for Grbl obeys them at once, in a comment too. In names of projects and bits they are replaced, like brackets and everything that is not ASCII.

### Where this comes from

| What | Source, checked 2026-12-31 |
|---|---|
| Commands of Grbl, and the characters it obeys at once | [Grbl v1.1 Commands](https://github.com/gnea/grbl/wiki/Grbl-v1.1-Commands) |
| When Grbl refuses an arc; what `M2` resets | [gcode.c](https://github.com/gnea/grbl/blob/master/grbl/gcode.c) |
| Jogging only while idle | [system.c](https://github.com/gnea/grbl/blob/master/grbl/system.c) |
| Lines of up to 80 characters; HackCAD writes 70 at most | [protocol.h](https://github.com/gnea/grbl/blob/master/grbl/protocol.h) |
| Meaning of the generic commands, `;` and `()` comments, `G4 P` in seconds | [LinuxCNC G-codes](https://linuxcnc.org/docs/stable/html/gcode/g-code.html), [M-codes](https://linuxcnc.org/docs/stable/html/gcode/m-code.html) |

**Not confirmed, and therefore not used or named as a limit:** what Carbide Motion does at `M0` and `M6`; which firmware settings the machine at the space has; the dialects of Mach3, UCCNC and others, which are not offered.
The 10 mm, 2 mm, 3 s and 0.01 mm are assumed by the requirement.

## When a dry run is due again

The confirmation belongs to the profile as it was. All of the profile counts: travel, axes with direction and scale, units, file mode, template and controller, spindle and how it is switched, speeds, feeds, probe, how Z is measured again and tapping. A value that is added to the profile later counts by itself.
The air-cut test is of the machine and not of a job; it has [its own rules](machine-setup.md#the-air-cut-test).
Left out are its name, where its values come from, the acceleration, which only the run time is worked out with, and the note about the air cut.

As long as no air-cut test confirms the machine, dialog, question before cutting for real, setup sheet and the heading of each file say so. That does not keep a job from being posted.

## Known limits

- **Never run on a machine.** All checks are calculations.
- **The values of the Shapeoko 3 XL** are published ones and were not compared with the machine at the space, among them travel, feeds and the kind of Z axis.
- **No threads on the Shapeoko.** Its router cannot turn back.
- **Z zero is set by hand.** The block `probe` of a template is used only by the program that measures a [height map](height-map.md#the-probing-program), and no machine that comes with HackCAD has one.
- **The commands of a template** have no form; they are written into the file of the machine. Its other values are changed in the [setup of the machine](machine-setup.md), which opens from Job setup.
- **HackCAD cannot see where the blank sits.** Dialog and sheet give the room that is needed on each side of zero.
- **What was posted** is remembered on this computer; for a project without a file only while it is open. A changed file on the disk is not noticed, and neither is one that was renamed, moved or posted on another computer. A file on a card is named only while the card is in the computer.
- **Special commands** of a controller that are not on the list above, such as drilling cycles or macros, cannot be used in a template.
- **What Carbide Motion does with `G91.1`** is not confirmed. Grbl 1.1 has the command.
- **A new drawer of a bit** does not make the posted files out of date.

## Tests

The tests have a small controller of their own, `tests/core/cam/interpreter.h`. It shares no code with the writer or the reader, keeps the modal state and complains about anything that is not stated before it is needed.

| Test | What it checks |
|---|---|
| `post_random_test.cpp` | Random parts, zeros, turns, bits, units and axes: the controller of the tests goes where the paths and the simulated job go, and never lower |
| `post_table_test.cpp` | The router table top on the Shapeoko 3 XL in mm and inches, also with a decimal comma in the system; hostile names; the room around zero |
| `post_file_test.cpp` | Order of the steps at start, change and end, dry run, one file per bit, reversed axes, scales, arc centres, names of files, spindle starts that hide in a template, threads; faults put into a file are found |
| `post_refused_test.cpp` | A job for each reason that is refused, and that no folder changes |
| `post_save_test.cpp` | All files or none: full disk, closed folder, names that are taken |
| `post_api_test.cpp` | The C functions: no request gets past a reason, stopping |
| `viewport_post_test.cpp` | The dialog: reasons and their buttons, dry run and its question, Enter and Escape, saving, files out of date and files left from earlier posts |
| `setup_sheet_run_test.cpp` | The text of the printed page, two setups and eight bits on one page |

What only a person can check, on the real machine, stands in TC-M1 of R-CAM-024 and R-CAM-026 to R-CAM-028.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-31 | The page (#96) |
| 2 | 2026-12-31 | After a review (#96): scale is a factor, hidden spindle starts, files left from earlier posts, names of files, the whole profile counts for a dry run, the way of arcs |
| 3 | 2026-12-31 | The box for a circuit board on the setup sheet (#100) |
| 4 | 2026-12-31 | Values of a machine are changed in its setup (#97) |
| 5 | 2026-12-31 | A machine that no air-cut test confirms is named as such (#97) |
| 6 | 2027-01-01 | Height maps and their reasons, and the block for a probe (#101) |
| 7 | 2027-01-01 | The one spot for Z beside a stop for another bit (#101) |
