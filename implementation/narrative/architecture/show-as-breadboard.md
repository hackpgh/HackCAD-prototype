---
title: Show as breadboard
---

# Show as breadboard

How HackCAD draws a breadboard from a circuit, as the code on `main` is built (#133). It implements R-ELEC-045 on the page SCR-ELEC-01. The opposite way, from a breadboard to a circuit board, is
[Promote](promote-and-jumpers.md). Holes, wires and the list of connections are those of [proto boards](proto-boards.md).

## What a member can do

- **Show as breadboard** stands in the view Breadboard when the project has no breadboard yet, and in the strip over a perfboard or stripboard. One click places the parts, adds the wires and opens the result.
- The breadboard is a **board of its own**. It is kept with the project, every part and wire on it can be changed, and it does **not** follow later changes of the circuit board. The line under it says so.
- When the project has a breadboard, that one is opened. **Draw again…** over it starts over after a question, in the same place, as one undo step.
- **Not shown here** in the panel names each part that is missing, with the reason.
- A large circuit takes time. The window stays usable, and **Stop** or Esc ends the work with nothing changed.

## What is placed where

- A half breadboard is tried first, then a full one, then two, three and four full ones. The first on which all parts have room and all connections can be made is taken; if there is none, the one that comes nearest.
- Several full breadboards are one layout, drawn one below the other. Holes of the second have `2:` before their name, such as `2:a18`.
- A part can only stand where a member could put it, by the same rules (`legs.h`). Parts with two rows of legs stand across the channel.
- The main supply has the top + rail and the main ground the top − rail. The rails below carry the same nets when more than one group of holes below the channel needs them.
- Flat wires run along rows and columns, go round parts and never use a hole twice. Flexible wires go from board to board. On one board they are the last resort, where no flat wire finds a way.
- **Parted rails.** The rails of many full breadboards are cut in the middle, and nothing on the board says so clearly. Each rail of a full board that carries a net therefore has a short wire from hole 25 to hole 26.
  On a board whose rails run through it does no harm.

| Not shown, because | Example |
|---|---|
| soldered onto a surface, no legs for holes | USB-C socket, chips for surface mounting |
| does not stand on a board | motor, battery with wires |
| legs off the grid of 2.54 mm | plugs with a pitch of 2 mm |
| too wide, or its rows too close | a module that covers the holes beside its legs |
| no footprint in the library | a part with a name only |
| no room | more than four full breadboards hold |

## Why it can be trusted

A breadboard that is wired wrongly can destroy parts, so the result is checked twice:

- **In the app**: when a layout is done, its joined holes are compared with the circuit by the code that also shows extra connections (`wiring.h`). If two nets would be joined, nothing is kept and a sentence names them.
  Connections that could not be made are counted in the line under the board and stay dashed.
- **In the tests**: `tests/core/breadboard_walk.h` walks over holes, rails, legs and wires with its own idea of what a breadboard joins and shares no code with the app. It compares the night light, large circuits and circuits at random with
  their netlists, once with whole rails and once with rails parted after hole 25.

What nobody can check is the real part: whether the pins of the module in the hand are in the order that the library has, and whether the rails of the real board are marked the same way.
No breadboard drawn by HackCAD has been built yet.

## How it is built

```mermaid
flowchart LR
  net["netlist"] --> place["breadboard_place.h<br/><small>where parts stand</small>"]
  legs["legs.h<br/><small>allowed places</small>"] --> place
  place --> wires["breadboard_wires.h<br/><small>rails and wires</small>"] --> maker["breadboard_maker.h<br/><small>sizes, check</small>"]
  ground["breadboard_ground.h<br/><small>holes taken and covered</small>"] --- place & wires
  check["wiring.h"] --> maker
  maker --> plan["view breadboard_plan"] --> mode["BoardMode"]
  maker --> cmd["command show_as_breadboard"]
  mode --> cmd
```

The window first asks for `breadboard_plan`, which runs beside it and can be stopped. `show_as_breadboard` then keeps the remembered result at once. Lengths are whole micrometres and every choice between equals has a fixed order,
so the same circuit gives the same breadboard on every computer; a test holds one to a fixed sum.

## Tests

| Test | What it proves |
|---|---|
| `tests/core/breadboard_test.cpp` | R-ELEC-045 TC-1 and TC-2, circuits at random, several boards, no room, stopping |
| `tests/shell/viewport_circuit_views_test.cpp` | R-ELEC-045 TC-3, the question before drawing again, the list of missing parts, Stop and Esc |
| `tests/shell/screens/elec_breadboard.cpp` | SCR-ELEC-01 E19 and E20 |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2027-01-02 | The page (#133) |
