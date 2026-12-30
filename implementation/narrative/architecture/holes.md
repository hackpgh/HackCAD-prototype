---
title: Holes and threads
---

# Holes and threads

How the Hole tool works in the window and in the core, as the code on `main` is built (#42). It implements R-FEAT-016 (holes from a library
of sizes), R-FEAT-017 (threads shown or modelled) and R-MACH-004 and R-MACH-005 (the sizes of the standards) on the screens SCR-MODEL-08 and
SCR-MACH-03, which are one panel, and is built like the other model tools of
[Extrude, Revolve, Sweep and Loft](model-tools.md): a `ModelOperationMode` with a panel and a live ghost, one `add_hole` command, one step
that is rebuilt as [Rebuilding the model](rebuilding.md) says.

## From a click to a step

```mermaid
flowchart TD
  pick["Click on a flat face of a body<br/><small>region_pick.h: faceAt()</small>"] --> view["hole_place view<br/><small>the face's name, X and Y in its frame</small>"]
  view --> mode["HoleMode<br/><small>a ModelOperationMode</small>"]
  mode --> panel["HolePanel<br/><small>type, size, depth, positions, thread</small>"]
  mode --> ghost["PreviewGhost<br/><small>blue; red when it cannot be built; amber with a check</small>"]
  panel -->|"Enter or OK"| cmd["add_hole"]
  cmd --> doc["core::Document<br/><small>a step hole-N in the part</small>"]
  doc --> worker["eval::Worker<br/><small>model_holes.cpp, kernel</small>"]
```

A click on a flat face puts a hole there; more clicks on the same face add more holes to the same step, a click on another face starts
again on it. The positions are in the panel as X and Y in millimetres and can be typed. One undo step per tool run: Enter or OK sends one
`add_hole` and selects the new step; Esc or Cancel sends nothing.

## The holes of a router base (R-LIB-016 C2)

In a project whose shelves include Router bases, the panel has the row Pattern (E8): None, the listed bases, and the plates that members
have measured. With a pattern chosen, the size becomes the clearance of the base's screw (or the measured hole), and one click puts all its
holes on the face at once:

- on a **round edge**, such as the bit opening, they lie around its centre. The step keeps the edge, so the holes move with the opening. The
  view `hole_place` takes the `edge` and answers with its centre and the flat face beside it; an edge under the pointer is taken before the face;
- on a **point** of the face, they lie around that point.

The numbers come from the entry when the pattern is chosen; the step holds them, and a library entry that changes later changes no
project. A pattern cannot be turned, and on a face seen from below it is mirrored. Without a pattern, clicks do what they did before.

## Standard sizes (R-MACH-004, R-MACH-005)

All sizes of screws are in one file, `data/holes/screw-holes.json`: M2 to M12 coarse, and #4 to 1/2 in as UNC and UNF. For each size it holds the
thread with its pitch, the tap drill, the clearance holes Close, Normal and Loose, the head and counterbore of a socket head screw, and the head of
a flat head screw. An inch drill also has its name, such as #7 or 17/64. The build puts the file into the program (`cmake/HackCADData.cmake`).
Every number names its source, and every source its edition, its link, the date it was checked and what a second source said.

| Numbers | Source | Second source |
|---|---|---|
| Metric threads | [ISO 262:1998 as IS 4218-4](https://law.resource.org/pub/in/bis/S01/is.4218.4.2001.pdf), [ISO 724:1993 as IS 4218-3](https://law.resource.org/pub/in/bis/S01/is.4218.3.1999.pdf) | the smallest diameter follows from the pitch |
| UNC and UNF | [NBS Handbook H28 (1969), table A3.1](https://nvlpubs.nist.gov/nistpubs/Legacy/hb/nbshandbook28-1969p1.pdf) | [Unbrako guide](https://www.unbrako.com/images/downloads/engguide.pdf), [LittleMachineShop](https://littlemachineshop.com/reference/tapdrill.php): agree |
| Metric tap drills | [chart after ISO 2306:1972](https://amesweb.info/Screws/metric-tap-drill-chart.aspx) | [LittleMachineShop](https://littlemachineshop.com/pages/tap-clearance-drill-sizes): M12 is 10.3 there, not 10.2 |
| Metric clearance | [ISO 273:1979 as IS 1821](https://law.resource.org/pub/in/bis/S01/is.1821.1987.pdf) | [MechaniCalc](https://mechanicalc.com/reference/fastener-size-tables): agrees |
| Inch clearance | [chart after ASME B18.2.8](https://amesweb.info/Screws/clearance-hole-chart.aspx) | MechaniCalc: agrees; older charts have smaller holes |
| Metric socket heads | [ISO 4762:2004 as IS 2269](https://law.resource.org/pub/in/bis/S01/is.2269.2006.pdf) | knurled heads are up to 0.27 mm wider |
| Metric counterbores | [IS 3406-2:1986](https://law.resource.org/pub/in/bis/S01/is.3406.2.1986.pdf) | the Unbrako guide has other widths, 0.75 mm less to 0.5 mm more |
| Metric flat heads | Unbrako guide (ISO 10642); M2 and M2.5 [ISO 2009 as IS 1365](https://law.resource.org/pub/in/bis/S01/is.1365.2005.pdf) | FreeCAD's table of ISO 10642: agrees from M3 |
| Inch heads | Unbrako guide (ASME B18.3) | tables of bd_warehouse and FreeCAD: agree but for rounding |
| Inch counterbores | Unbrako guide | none found |

All were checked on 2026-12-28. ASME B1.1, B18.2.8 and B18.3, ISO 2306 and DIN 974-1 themselves were not read.

- **The tap drills** leave between 68 and 80 % of a full thread. The panel says how much for the drill that is chosen, on hover over the result.
- **A blind thread** keeps its own depth on the step; the drill goes three pitches deeper (`drilled_depth()`), with its point below that.
- **A drill of one's own** must lie between the smallest and the largest diameter of the thread. `refused_drill()` says so for the command and for a
  rebuild. Another thread takes the own drill along when it can, else the change is refused.
- **Other own sizes** (`diameter`, `head`, `headDepth`) are stored only when they were typed over. Another screw or type drops them.
- **A head recess** must leave 1 mm of the part below it; else the step is refused.
- **Warnings** for a blind thread: "The drill comes out the other side." and "The drill leaves less than 1 mm below it." They count the point of the
  drill, and the step can still be added. The button Make it a through hole answers both.
- **Older projects** store the ID of a size, so their holes take the checked numbers at the next rebuild (`hole` and `split` are at version 2): inch
  clearances and countersinks, metric counterbores and the depth of drilled blind threads can change a little.

To add a size, add it to the file with its source; `every_size_hangs_together` checks its numbers against each other.

## In the shell

| File in `src/shell/` | What it does |
|---|---|
| `hole_mode.h` | `HoleMode`: the tool `hole` (key H). Asks the core where a click lies on the face (`hole_place`), keeps the face and the positions, hands the panel's arguments to the ghost through `preview()`, and says in the hint what does not go together. Listed once in `buildModes()` (`workspace_modes.cpp`). The button Hole wizard of a machining project (`hole_wizard`) opens the same tool with Tapped chosen |
| `hole_panel.h` | `HolePanel`: the type as six picture buttons in two columns (E1, pictures `hole-*` in `pictures_kinds.cpp`), the standard, Metric, UNC or UNF, by the units of the project, the size from the library (E2, read from the view `hole_sizes`), the closeness of a clearance hole and the result in one line, the diameter and the head rows the type has (E3), marked as an own size when typed over, with Back to standard, Through or Depth, and the length of an insert (E4), the positions with a cross to take one out (E5), the thread as Shown only or Modelled (E6) and the angle of a slot (E7). It builds on `operation_panel_parts.h` as the other panels do; the size of its pictures follows the interface scale (`whenScaled`) |
| `hole_panel_sizes.cpp` | The part of `HolePanel` that deals with sizes: the standards, screws and inserts, what is filled in from the library and marked as the member's own, the patterns of router bases, the rows each type shows and the words of the result |
| `preview_ghost.h` | Besides the blue ghost and the red one, `check()`: a step that is built but worth a look (a thread finer than the printer can make) is drawn in amber (`theme.h`: `ghostCheck`) with its words under the fields, and can still be added |

## In the core

| File in `src/core/` | What it does |
|---|---|
| `features/hole_sizes.h` | The library: metric screws, the unified inch screws and heat-set inserts, each with clearances, head, head depth, countersunk head and angle, tap drill and where the numbers come from (A-LIB-1); the screws are read from `data/holes/screw-holes.json`. A step stores the ID of its size, and of the numbers only those that were typed over |
| `features/hole.h` | What a hole is: its kinds, its form for a size (`form_of()`), the drill tip of a drilled hole, the depth of a countersink, what does not go together (`refused()`), the frame of a face (X level, from the project's origin as seen on the face) and the room under a position (`room_at()`, so a hole that runs out of the part is found) |
| `features/hole_commands.cpp` | The module `holes`: `add_hole`, `edit_hole`, and the views `hole_sizes`, `threads` (the threads of a part with name, drill and depths, for the texture drawing still to come and the CNC job) and `hole_place`. Adding and changing a step whose sizes may be formulas is shared with Revolve, Sweep and Loft: `add_step()` and `edit_step()` of `shape_commands.h` |
| `eval/model_holes.cpp` | `read_hole()` takes the face, its body and the printer's nozzle; `hole()` cuts each hole from the body, with its thread when it is modelled, and marks the step with "This thread may not print: use a heat-set insert." when the pitch is less than twice the nozzle (R-FEAT-017 C5) |
| `eval/steps.cpp` | The entry `hole`, version 2, sizes `diameter`, `head`, `headDepth`, `depth`, `length`, placed onto the body of its face |
| `kernel/thread.h` | `thread_cutter()`: the ISO 68-1 thread as a solid to cut, in a hole or on a shaft, with half the printer's clearance on each flank, pitch 0.4 to 4 mm and at most 20 turns; `crossings()`, where a line enters and leaves a solid |
| `eval/preview.h`, `hc_preview.cpp` | A preview carries the `check` of its step, so the ghost can show it |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/hole_test.cpp` | The library, the forms, the commands and what they refuse, the steps cut into a block (R-FEAT-016 TC-1 to TC-4, TC-7; R-FEAT-017 TC-1, TC-3) |
| `tests/core/screw_hole_test.cpp` | The sizes of the standards against the check values and against each other, drilled depths, another thread, own drills, warnings, clearances, countersinks, counterbores, the hole table and callouts (R-MACH-004 TC-1, TC-2, TC-4; R-MACH-005 TC-1 to TC-3) |
| `tests/core/thread_test.cpp` | The thread cutter in a hole and on a shaft, its limits (R-FEAT-017 TC-2) |
| `tests/shell/viewport_hole_test.cpp` | The tool in the window: an M4 counterbore by its size (R-FEAT-016 TC-5), a tapped hole that is too fine is amber and can still be added (TC-6), Esc leaves the project as it was; also at 200 %; the pattern of a base around an opening and around a point (R-LIB-016 TC-1, TC-2); the warning with its button and UNC first in inches (R-MACH-004 TC-3), the mark of an own size (R-MACH-005 TC-3), Hole wizard |
| `tests/shell/screens/model_hole.cpp` | The screen SCR-MODEL-08 against its mockup ([Screens and mockups](screens.md)) |
| `tests/shell/screens/model_threads.cpp` | The screen SCR-MACH-03, with a drill that comes out, an own size and a countersink in inches |

## Known limits

- Holes are placed by clicking on a flat face and typing X and Y; sketch points and "Centred on" an edge are not in the panel yet (the
  core takes an edge). A slot's direction is an angle, not a line or an edge.
- The panel offers the patterns of router bases only; [Pattern](patterns.md) can repeat the step through the command.
- Metric fine threads, and the heads of slotted and cross-recess screws, are not in the table: type those sizes. No open source confirmed the
  heads of ASME B18.6.3.
- There is no choice of a looser thread for steel; type a larger drill.
- A thread on a round shaft is in the kernel but not a step yet; the texture of a shown thread is not drawn yet (the view `threads` gives
  its data).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-18 | The page: the Hole tool, its library, the thread cutter and the amber ghost (#42) |
| 2 | 2026-12-27 | Pattern exists (audit, #371) |
| 3 | 2026-12-28 | The holes of a router base, around an opening or a point (#83) |
| 4 | 2026-12-28 | The sizes of the standards with their sources, UNC and UNF, closeness, own sizes, warnings, Hole wizard (#86) |
| 5 | 2026-12-30 | `hole_panel_sizes.cpp`: the sizes of the Hole panel in their own file; nothing visible changed (refactor, #406) |
| 6 | 2026-12-30 | Refactor (#407): the picture tables are in files of their own by area |
