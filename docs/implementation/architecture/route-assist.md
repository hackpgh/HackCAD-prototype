---
title: Route assist and the ready game controller
---

# Route assist and the ready game controller

How HackCAD finds traces for a net by itself, and the finished controller board that comes with it, as the code on `main` is built (#118).
It implements R-ELEC-012 (route assist) and R-ELEC-013 (controller template and the KiCad suggestion) on the page SCR-ELEC-02 and the dialog DLG-ELEC-01, for A-ELEC-1 and A-ELEC-2.
Boards, their rules and the design check are described in [Circuit boards](circuit-boards.md).

## What a member can do

- Click a dashed blue line, a trace or a pad and then **Assist** in the panel. All open connections of that net get their traces, and one Undo takes them away again. Assist is
  also in the menu of the right mouse button and beside a line about open connections in the design check.
- Traces made this way are **not locked**. A later search may push them aside, and the message says how many it moved. Traces drawn by hand are locked when they are finished, so nothing moves them.
  Switching **Lock** off in the panel lets a hand-drawn trace make room too.
- When a net has no way, the board stays as it was. The message names what is in the way and offers what can help: unlock those traces, or use a second copper layer.
- A part that is not on the board yet is named. The other connections of the net are made.
- **Tidy routing** draws all traces anew that are not locked, and keeps the result only when they are shorter in all.
- A search that takes longer than a moment says so, with **Stop** beside it; Esc stops it too. The window goes on working. When the board was changed meanwhile, nothing is added and "Look again" is offered.
- **Board**, **Game controller** makes a finished board: ten buttons, an analog stick with its ADC and a Raspberry Pi Zero 2 W. It can be changed like any other.
- With more than 50 connections on a board, the panel suggests KiCad once. **Not now** is kept with the board. **Link a KiCad file** opens Add board with that card chosen ([Boards linked from KiCad](kicad-link.md)).

## How it works

```mermaid
flowchart TD
  page["BoardMode::assist()"] -->|"view route_assist,<br/>on a thread of the core"| assist["route_assist.h<br/><small>one net, or all loose traces</small>"]
  assist --> map["route_map.h<br/><small>what each point costs</small>"] --> grid["route_grid.h<br/><small>the cheapest way</small>"]
  assist --> room["make_room.h<br/><small>push loose traces aside</small>"] --> map
  assist --> guard["made_worse()<br/><small>copper and design check</small>"]
  assist -->|"suggestion"| page
  page -->|"command apply_routes"| guard
```

| File | What it does |
|---|---|
| `src/core/electronics/route_grid.h` | A point every 0.1 mm on each layer, and the cheapest way between two sets of points |
| `src/core/electronics/route_map.h` | The costs of the points, from the outline, holes, areas and copper of other nets |
| `src/core/electronics/make_room.h` | Pushes loose traces aside; each keeps its ends, layer, width and joints |
| `src/core/electronics/route_assist.h` | Routes a net, tidies a board, and says whether a board got worse |
| `src/core/electronics/route_commands.cpp` | The command `apply_routes` and the view `route_assist` |
| `src/core/electronics/board_template.cpp`, `data/board_templates/game-controller.json` | The command `insert_board_template` and the ready board |
| `src/shell/board_mode_assist.cpp` | Starts and stops a search, and puts its result in words |

For each open connection, shortest first, the search goes through three steps:

1. **All other copper blocks.** A way without vias is taken when it is at most 1.5 times as long as the best one with vias.
2. **Loose traces can be pushed**, at a cost. A trace that found no other place costs more the next time and then blocks. Several orders are tried, 30 attempts at most.
3. **Everything can be crossed.** This way is never drawn. It only tells which nets are in the way.

The way is found with A*, Dijkstra's algorithm led by the distance that is left (M. La Rocca, "Advanced Algorithms and Data Structures", chapter 14). The costs are whole numbers and nothing is drawn by lot,
so the same board gives the same traces.

## Why a board does not get worse

`made_worse()` compares the board before and after with the design check and with the copper that touches. A new or greater fault, a connection that is open now, or two nets that are joined now make it refuse. The
search asks it before it suggests anything. `apply_routes` asks it again on the board as it is then, so an old suggestion cannot do harm. It also refuses to move or remove locked items.

## Command and view

| Name | Arguments | What it gives |
|---|---|---|
| `route_assist` (view, also read apart) | `layout`; optional `net`, without it all loose traces | `change`, the number `routed`, and `open`: each connection without a way with its reason and what is in the way |
| `apply_routes` | `layout`, `change`; optional `net` for the name of the step | One undo step |
| `insert_board_template` | `template`: `game-controller` | A new board with its parts, nets and traces; the ground joins the net GND of the project, other nets get a number when their name is taken |
| `decline_kicad` | `layout` | The suggestion does not come back on this board |

`reason` is `unplaced`, `no_copper` (a pad on a side without copper), `in_the_way` or `no_way` (the edge, a hole or an area).

## The game controller

220 × 88 mm, two copper layers, 13 parts, 16 nets and 31 connections, with traces of 0.6 mm at 0.4 mm clearance. Its traces were made with route assist. The buttons are on the pins of the preset
Emulator controls ([the pin map](wiring.md)) and connect them to ground, so the program has to switch on the pull-ups. The stick is read through an ADS1115 at the I²C address 0x48, which it has with ADDR on ground
(Texas Instruments, [data sheet SBAS444E](https://www.ti.com/lit/ds/symlink/ads1115.pdf), table 7-2, checked 2026-12-31).

## Values of HackCAD's own

No paper backs these: the cost of a via, which is that of 1 mm of trace, and 5 mm when Tidy routing compares; the 30 attempts; the order of the connections; the size of the controller board and the places of its parts; 50 connections for the KiCad suggestion.

## Known limits

- **Nothing was milled, soldered or connected to a real Pi**, neither the controller board nor a board with traces from Assist.
- **Not the best traces, only allowed ones.** One net is routed after the other, and a net that is refused may have a way with other traces elsewhere.
- **Pushed traces stay on their layer**, and their vias do not move. Only Tidy routing draws them anew.
- **Traces do not follow a part that is moved** (#132). Assist can make the connection again; the old trace stays until it is deleted.
- **It does not move parts.** How well parts can be placed by themselves is the subject of [an experiment](auto-placement-spike.md) (#131).
- **It makes no jumper by itself.** When no way is found it offers **Make jumper** ([Promote and jumpers](promote-and-jumpers.md)).
- Boards of up to about 340 × 340 mm. A bent trace runs at 45° or along the sides.
- It works on milled boards, not on breadboards and other [proto boards](proto-boards.md).

## Tests

| Test | What it proves |
|---|---|
| `tests/core/route_assist_test.cpp` | R-ELEC-012 TC-1 and TC-2; what is refused and why; random boards; a board that changed meanwhile |
| `tests/core/route_time_test.cpp` | R-ELEC-012 TC-3: the time on a large board, and a search that is stopped |
| `RandomBoards` in `route_assist_test.cpp` | On random boards: clearance, width, edge, areas and connections, measured by `route_work.h` and not by the code of the program; locked items untouched; the same result twice |
| `tests/core/board_template_test.cpp` | R-ELEC-013 TC-1: every control has its pin, no fault, nothing open, names that are taken, one undo; the count for KiCad |
| `tests/shell/viewport_route_assist_test.cpp` | R-ELEC-012 TC-4 and R-ELEC-013 TC-2 with the mouse and keyboard |
| `tests/shell/screens/elec_board.cpp` | The states "no room" and "large" of SCR-ELEC-02 |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-31 | The page: Assist, Tidy routing, the game controller and the KiCad suggestion (#118) |
| 2 | 2026-12-31 | The suggestion of KiCad opens the card for it (#117) |
| 3 | 2027-01-01 | Make jumper where no way is found; Tidy leaves nets with a jumper alone (#129) |
| 4 | 2027-01-02 | Link to the experiment with automatic placement (#130) |
