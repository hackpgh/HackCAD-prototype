---
title: Promote and jumpers
---

# Promote and jumpers

How a tested breadboard becomes a board to make, and how a wire bridge takes the place of a trace that finds no way, as the code is built (#129).
It implements R-ELEC-017 and R-ELEC-018 on the screens SCR-ELEC-01 and SCR-ELEC-02, the dialog DLG-ELEC-02 and a page of
DLG-CAM-04. It builds on [proto boards](proto-boards.md), [circuit boards](circuit-boards.md), [Route assist](route-assist.md) and
[board milling](board-milling.md).

!!! warning "Not tried by hand"
    Automatic tests cover the night light from the breadboard to its milling job. No board with a jumper has been milled or soldered.

## What a member can do

- **Promote** in the strip above a breadboard makes a **Milled board** or a **Perfboard** of it. The circuit is the same, the breadboard stays as it is, and it is one undo step.
- The dialog starts with answers that work. It says at once when the parts do not fit, which parts are not on the breadboard, and which traces and gaps the bit allows.
- All connections of the new board start open, as dashed lines. Draw them, or let Route assist find the way.
- **Make jumper** (J) turns an open connection or a trace into a jumper: two pads with holes and a wire on the side of the parts. The rest stays copper.
- A jumper has a panel with its length, pad and drill. **Use 0 Ω resistor** swaps the wire for a part, and **Make trace** tries copper again.
- To place a jumper by hand, light a net, right-click an empty place and choose **Add jumper for the net here**.

Both need a board that is drawn in HackCAD. A board [linked from KiCad](kicad-link.md) is read-only and refuses both.

## Promote

```mermaid
flowchart LR
  proto["Proto board<br/><small>strips, rails, wires</small>"] --> read["connections it makes<br/><small>rail_nets.h</small>"]
  read --> net["circuit, with what was missing"]
  proto --> places["places of the parts<br/><small>arrange.h, promote_grid.h</small>"]
  net --> new["new board<br/><small>promote.h</small>"]
  places --> new
  new --> plan["view promote_plan<br/><small>what the dialog shows</small>"]
  new --> cmd["command promote_board"]
```

The view and the command use the same calculation, so the dialog cannot promise another board than the one that is made.

| Step | What happens |
|---|---|
| Connections | Every joined group of the breadboard is read. What the circuit lacks is added to it. Two nets with different names that touch are refused, because one of them would get lost |
| Rails | A rail with a ground pin is GND. One with supply pins of one voltage is named after it, such as 5V or 3V3. Any other rail in use asks for a name. A name that is taken is refused |
| Places | The arrangement of the breadboard is kept and centred. An axis is drawn together only as far as the board asks for it. Outlines and pads stay 2 mm inside the edge |
| Copper side | With the parts on the copper side the arrangement is mirrored |
| Other parts | Parts that are not on the breadboard go beside the others. Parts that no board takes, such as a motor on wires, are named |
| Perfboard | Parts sit on holes, with the same steps between them, and all connections are open. Two legs in one hole are refused |

The machine in the dialog is asked only to warn when the board is larger than its travel. It is not kept with the board.
**Mill this board** chooses a machine of its own.

## How a jumper is found

1. The plan reads the selected connection, or takes the selected trace away.
2. It tries a distance of 0.1 in between the pads, then 0.2 in, up to 2.0 in, along the width and the height of the board.
3. For each pair of places it asks Route assist for the copper from the pads to both ends of the connection, at the rules of the board.
4. The first pair that the design check accepts is taken. When there is none, the board stays as it was and the message says why.

Other traces are not moved. The places are looked at on a grid, so a length with less than about 0.2 mm of spare room can be passed over.

**Make trace** takes the pads away and routes in copper. Pieces of trace that led to the pads can remain as stubs. Without a way the jumper stays, and the
message names the nets that are in the way. Route assist never makes a jumper by itself. When it fails it offers **Make jumper**.

## Where a jumper counts

A jumper belongs to the board, not to the circuit. Breadboard and schematic therefore show the connection and no extra part.

| Place | What the jumper does there |
|---|---|
| Connections | Joins its two pads, so the connection is made |
| Design check | Its pads follow the rules for rings, gaps, holes and edge. A wire over a part or over another wire is an error |
| Route assist and Tidy | Keep clear of its pads. Tidy leaves a net with a jumper as it is |
| Milling | Its pads are copper that no pass cuts into, and its two holes are in the drill operations. A change of a jumper makes a job out of date until **Update job** |
| Bill of materials | One line per jumper with its length, or a 0 Ω resistor |
| 3D board | A wire 1 mm above the side of the parts, with legs through the board |
| Saving and undo | Saved with the board. Each action is one undo step |

There is no build sheet yet (R-ELEC-047). The list of holes is the one of the milling job.

## Files, commands and views

| File | What it does |
|---|---|
| `src/core/electronics/promote.h`, `promote_grid.h`, `arrange.h`, `rail_nets.h` | The new board, the perfboard, the places and the names of rails |
| `src/core/electronics/jumper.h`, `jumper_views.h`, `jumper_commands.h`, `jumper_body.h` | The jumper, the search, the commands and its body in 3D |
| `src/core/electronics/route_change.h` | Traces to add and take away, shared with Route assist |
| `data/stock/8-circuit-board.json` | The two blanks |
| `src/shell/promote_dialog.h`, `board_mode_promote.cpp` | The dialog |
| `src/shell/board_mode_jumpers.cpp`, `board_paper_jumpers.cpp`, `jumper_fields.h` | The button, the arc and the panel |

| Command or view | What it does |
|---|---|
| view `promote_plan`, command `promote_board` | What the promotion comes to, and the promotion |
| view `jumper_plan`, command `make_jumper` | The jumper for a connection or a trace, and putting it on the board |
| view `jumper_trace`, command `make_trace` | The copper in place of a jumper, and putting it there |
| `add_jumper` | A jumper at a place, by hand |
| `change_jumper` | Pad, drill, and wire or resistor |

## Values

| Value | Where it comes from |
|---|---|
| 0.9 mm drill, 2.0 mm ring | R-ELEC-018. Each machine can have its own in its [setup](machine-setup.md), and each jumper too |
| Steps of 0.1 in, at most 2.0 in | R-ELEC-018 |
| Wire of 22 AWG, 0.644 mm | [Table of wire gauges](https://en.wikipedia.org/wiki/American_wire_gauge), after ASTM B258 (checked 2027-01-01). It fits a hole of 0.9 mm |
| A 0 Ω resistor reaches 5.08 to 30.48 mm | The lead span of the resistor in the [parts library](library.md) |
| Blanks of 70 × 50 and 100 × 70 mm | R-ELEC-017. Their thickness of 1.6 mm is marked **Not confirmed** |
| 30° bit with a tip of 0.1 mm when the space has none | R-ELEC-017 |
| 2 mm to the edge | R-ELEC-017 |

The jumper of the night light is 0.2 in long. Two rings of 2 mm beside a trace of 0.6 mm with gaps of 0.4 mm need 3.4 mm between the
holes, so 0.1 in is too short and 0.3 in is more than needed.

## Known limits

- Nothing lays out the board by itself (#131). [An experiment](auto-placement-spike.md) shows that it can work. Connections start open, and parts can overlap after they were drawn together. The design check names them.
- An overlap cannot be selected to make a jumper of it (#132). The trace or the connection can.
- A jumper cannot be dragged. Delete it and add it elsewhere.
- Clicking a jumper in the model tree opens its board and does not select the jumper.
- A blank is not turned by 90° to make the parts fit.
- Joining nets that were apart in the circuit can change the name of a net in the breadboard.
- It is not checked whether a wire of that length is sold.

## Tests

| Test | What it checks |
|---|---|
| `tests/core/promote_test.cpp` | Test cases of R-ELEC-017: night light, rails, places, refusals, perfboard |
| `tests/core/jumper_test.cpp` | Test cases of R-ELEC-018: length, no room, swap for a resistor, back to a trace, lists, 3D, saving and undo |
| `tests/core/cam/board_jumper_test.cpp` | The milling job has both holes, the isolation leaves the pads whole, and **Update job** follows a jumper |
| `tests/shell/viewport_promote_test.cpp`, `viewport_jumper_test.cpp` | The dialog, the button, the arc, the panel and the messages |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2027-01-01 | The page: a breadboard promoted to a board, and jumpers (#129) |
| 2 | 2027-01-02 | Link to the experiment with automatic placement (#130) |
