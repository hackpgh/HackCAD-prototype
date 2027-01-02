---
title: Breadboards and other proto boards
---

# Breadboards and other proto boards

How a circuit is laid out and wired on a breadboard, perfboard, stripboard or bus-pattern board, as the code on `main` is built (#119, #127). It
implements R-ELEC-003 (kinds of board and their joined holes), R-ELEC-004 (parts on the holes), R-ELEC-005 (joined holes on hover), R-ELEC-006
(wires, solder bridges and strip cuts) and R-ELEC-007 (open connections and the next wire) on the dialog DLG-ELEC-01 and the page SCR-ELEC-01, for A-ELEC-1. The parts and their connections come from [the project netlist](electronics.md); the
page, its panel and the library parts are those of [circuit boards](circuit-boards.md).

## What a member can do

- **Board**, then **Proto board**, shows the four kinds with a picture of their holes. Full, Half and Mini are one click each. The others ask for columns and
  rows, 24 × 18 to start.
- The board opens from above, with column 1 at the left and row j at the top. **Back to 3D** leaves it; its row in the model tree opens it again.
- **Parts** are dragged from the library, or picked in the list "Not on the board yet" and put down with a click. They snap to the holes. R turns
  a part. A part with two rows of legs turns itself across the middle gap when that is how it fits.
- While a part moves, every hole under its legs has a green ring with a tick or a red ring with a cross. When it cannot stay
  there, its outline turns red and one sentence says why.
- One leg of a resistor, an LED or a photoresistor can be dragged to another hole, or its hole typed in the panel.
- **Pointing at a hole** marks all holes that the board joins to it with a band and larger holes, and says what is in them: "Column 19, rows f–j: LDR1 leg,
  R2 leg · A0". The arrow keys do the same, and a screen reader says the words.
- **Wire** (W) joins two holes with two clicks. Shift+click bends the wire at a hole on the way. While the tool is on, the next connection to make is lit in
  blue with a dashed line between its two ends; **Tab** goes to the one after it. The arrow keys and Enter do the same without a mouse.
- **Flat jumper** or **Flexible** in the panel is the style of the next wire. A flat one says its length in inches. Wires on a supply net are red, on
  ground black, and every other net keeps a colour of its own.
- **Wires** in the panel lists every connection, with a tick when it is made. The status line says how many are left, such as "7 unmade".
- **Bridge**, on a perfboard or bus-pattern board, joins two neighbouring pads with solder. Dragging over pads makes a trail.
- **Cut strip**, on a stripboard, parts the strip at a free hole. With each strip cut in the middle between its rows of pins, a Nano fits on a stripboard.
- **Underside** turns the board over from left to right, as in the hand. Bridges, cuts and wires below are made there; the parts show through, pale.
- A wire between two nets that both have a name is refused with their names. One that joins pins the circuit did not have together adds that
  connection, says which and offers **Undo**.
- When the board joins what the circuit keeps apart, the place is marked "⚠ Extra connection" and the panel says what is joined. The circuit is not changed.
- Taking a wire away leaves its connection open. **Remove the connection too** takes it out of the circuit.
- **Power rails** in the panel gives each rail a net. **Delete this board** takes the board away; the circuit stays.
- **Promote** makes a milled board or a perfboard of it, with the parts in the same arrangement ([Promote and jumpers](promote-and-jumpers.md)).
- **Show as breadboard** goes the other way and draws a breadboard from the circuit ([Show as breadboard](show-as-breadboard.md)).

A project can have several boards of the same circuit. A part that is new is added to the circuit, so it shows up as "not on the board yet" on the others.

## Which boards they are

The measures are those of BusBoard Prototype Systems, read from its data sheets on 2026-12-28. No other maker's boards are modelled.

| Board | Data sheet | What was taken from it |
|---|---|---|
| Breadboard, full | [BB830 Rev 7](https://www.busboard.com/documents/datasheets/BPS-DAT-(BB830)-Datasheet.pdf) | 63 columns, 830 holes, four rails of 50 holes in groups of five |
| Breadboard, half | [BB400 Rev 7](https://www.busboard.com/documents/datasheets/BPS-DAT-(BB400)-Datasheet.pdf) | 30 columns, 400 holes, four rails of 25, 84.0 × 54.3 mm |
| Breadboard, mini | [BB170 Rev 4.00](https://www.busboard.com/documents/datasheets/BPS-DAT-(BB170)-Datasheet.pdf) | 17 columns, 170 holes, no rails, 45.7 × 35.6 mm |
| Bus-pattern board | [SB400 Rev 4.00](https://www.busboard.com/documents/datasheets/BPS-DAT-(SB400)-Datasheet.pdf) | Five holes joined on each side of the gap, four rails |
| Stripboard | [ST3U Rev 4.00](https://www.busboard.com/documents/datasheets/BPS-DAT-(ST3U)-Datasheet.pdf) | Strips along the length, 2.54 mm apart |

- **The rails run through** from end to end. Other makers split them in the middle of a full board. On such a board the two halves need a wire that
  HackCAD does not ask for, so check yours with a meter.
- The four rails are not joined to each other. That takes wires, as on the real board.
- The sheet of the full breadboard gives no size in mm. 165.1 × 52.7 mm and the distance of the rails were measured in its drawing.
- The two extra rails and the pads in the middle of the SB400 are not modelled.
- A perfboard or stripboard is as large as its holes, columns × rows × 2.54 mm. A real board has a rim. Its row a is at the top.

## Holes and what joins them

A hole is named by its row and column, `a18`. A hole of a rail has the sign of the rail and its number **along the rail**: `+3` and `-3` at the
top, `bottom+3` and `bottom-3` below. The rails skip every sixth place, so `-16` is not above column 16.

```mermaid
flowchart LR
  type["type, columns, rows"] --> holes["holes.h<br/><small>every hole, its place and its group</small>"]
  extra["bridges and cuts<br/><small>of the layout</small>"] --> holes
  lib["library part<br/><small>pins, longest and shortest lead</small>"] --> legs["legs.h<br/><small>hole of each leg, or why not</small>"]
  holes --> legs --> put["command place_in_holes"]
  legs --> preview["view hole_preview"]
  holes --> board["views proto_board, joined_holes"]
  preview --> page["BoardMode, BoardPaper"]
  board --> page --> put
```

`holes.h` works out the groups from the type and size each time; nothing of it is kept in the file. Solder bridges join groups and strip cuts part them.
**Wires join nothing there.** `wiring.h` goes on from the groups: those that bridges or wires connect are one *conductor*. It compares the conductors
with the netlist, which is the truth, and finds three things: the connections that are made, those still open (the shortest lines that would
join the conductors of a net), and the *extras*, where a wire, a bridge or a group of holes joins what the circuit keeps apart. The preview and the command ask the same function in `legs.h`, so what looks right can be put down.

The page draws the holes from one answer of the view `proto_board`, which has the group of each hole. Hovering looks up the group there and asks
the core nothing. On a full breadboard a move took 2.5 to 3 ms on an Apple M5 Pro, and the marks under a dragged Nano at most 15 ms.

| File | What it does |
|---|---|
| `src/core/electronics/holes.h` | The holes, rails and groups of each kind of board |
| `src/core/electronics/legs.h` | Where the legs of a part go, and why not |
| `src/core/electronics/links.h` | The shortest lines that join what is still apart; milled boards use it too |
| `src/core/electronics/wiring.h` | Conductors, connections made and open, extras, lengths and colours of the wires |
| `src/core/electronics/join_nets.h` | When two nets become one and when not; the command `connect_pins` uses it too |
| `src/core/electronics/proto_commands.cpp`, `wire_commands.cpp`, `proto_views.cpp` | Commands and views |
| `src/shell/proto_types.h` | The kinds and sizes in the dialog |
| `src/shell/hole_sheet.h`, `board_paper_holes.cpp` | The holes and the parts on them, drawn and found under the pointer |
| `src/shell/board_paper_wires.cpp` | Wires, solder, cuts and lines to the next hole: drawing and clicks |
| `src/shell/board_mode_wires.cpp` | The tools, the messages with Undo or Remove the connection too, the menu and the count in the status line |
| `src/shell/wire_fields.h` | The list Wires, the style and the selected wire, in the panel |
| `src/shell/proto_fields.h` | Holes of the legs, power rails and Delete this board, in the panel |

## Commands and views

| Command | What it does |
|---|---|
| `add_layout` | With `type` and, for the kinds that have a choice, `columns` and `rows`. Other sizes than 1 to 100 are refused with `size_out_of_range`. The top + rail takes the supply net with the most pins, the top − rail the ground net |
| `place_in_holes` | Puts a part of the netlist, or a new one from the library, with its first leg in `hole` or its middle at a point; `to_hole` is for the second leg of a part with two leads |
| `take_off_board` | Takes a part off; it stays in the circuit |
| `set_part_value` | The value of a part, such as 220 Ω, on all its boards |
| `set_rail_net` | The net of a power rail, or none |
| `add_wire` | A wire from hole `from` to hole `to`, with `bends`, a `style` (`flat` or `flexible`) and a `side`; `bottom` is below the board |
| `delete_wire` | Takes the wire between two holes away; the circuit stays |
| `solder_bridge` | Two neighbouring pads: joins or parts them. More than two: adds the bridges that are missing along them |
| `cut_strip` | Cuts the strip at a free hole of a stripboard, or mends it |
| `remove_connection` | Takes the connection between two pins, or a pin and a rail, out of the circuit |
| `delete_layout` | Takes a proto board away. It refuses a milled board, whose 3D body others may use |

The view `proto_board` has all that is drawn, with `wires`, `bridges`, `cuts`, `connections` (each made or not), `unmade` and `extras`; `joined_holes` one group with what is in it, and `hole_preview` where a part would land.

A part is refused with one of these reasons, and nothing changes:

| Reason | When |
|---|---|
| `off_board` | A leg is beyond the holes |
| `hole_used` | Another leg or a wire is in the hole |
| `not_straddling` | A part with two rows has both in one half of a breadboard |
| `shorted` | Two legs that the part does not join inside stand in joined holes |
| `off_grid` | Its legs are not a multiple of 2.54 mm apart |
| `lead_span` | The two holes are too close or too far apart for its leads |

A wire, bridge or cut is refused in the same way:

| Reason | When |
|---|---|
| `hole_used` | A leg or another wire is in the hole. Below the board a wire may end at the pad of a leg |
| `already_joined` | The two holes are connected already |
| `net_name_conflict` | Both sides are on nets with given names, such as 5V and GND |
| `not_adjacent` | The pads of a bridge are not next to each other in a row or column |

With 30 parts and 60 connections on a board, working out the view after a wire took 0.3 ms (median, Apple M5 Pro).

## Known limits

- **Five parts do not fit** because their legs miss the 2.54 mm grid: battery plug, USB-C socket, analog stick, barrel jack and potentiometer.
- **A Nano on a stripboard needs 15 cuts first**, one under each pair of pins. The refusal does not say that cutting helps.
- **Two nets in one column are not refused**, only marked as an extra connection. There is no design check of a proto board.
- **A wire to a rail without a net does not give the rail one.** It is chosen under Power rails.
- **A wire stays when its connection is removed from the circuit.** It is then marked as an extra connection until it is deleted.
- **A wire cannot be moved or bent afterwards.** Delete it and draw it again.
- **The lengths of flat wires are not a parts list yet**, and nothing checks whether a jumper of that length is sold.
- **Holes under a part's body are not blocked**, only those its legs are in.
- **A board made before the circuit has nets has rails without a net.** They are chosen by hand under Power rails.
- **The nets of the rails are not in the circuit file for HackBench.**
- How far the leads reach is our own judgement: resistor 5.08 to 30.48 mm, LED 2.54 to 15.24 mm, photoresistor 2.54 to 20.32 mm.
- Proto boards have no 3D body, so Job setup does not list them; in a project without any body it says "Draw a part first. A job cuts a body." Nothing was built on a real board from a layout.

## Tests

| Test | Covers |
|---|---|
| `tests/core/proto_test.cpp` | `ProtoBoards.*`: R-ELEC-003 TC-1 to TC-3; `ProtoParts.*`: R-ELEC-004 TC-1 and TC-2; `JoinedHoles.*`: R-ELEC-005 TC-1 |
| `tests/core/wires_test.cpp` | `ProtoWires.*`: R-ELEC-006, with the Nano on a cut stripboard; `OpenConnections.*`: R-ELEC-007 |
| `tests/shell/viewport_wires_test.cpp` | R-ELEC-006 TC-3 and R-ELEC-007 TC-2 with the mouse and keyboard; that holes, bridges, cuts and wires are at the mirrored place on the underside |
| `tests/shell/viewport_proto_test.cpp` | R-ELEC-003 TC-4, R-ELEC-004 TC-3 and R-ELEC-005 TC-2 with the mouse and keyboard, and how quick they are |
| `tests/shell/screens/elec_breadboard.cpp`, `dlg_add_board.cpp` | The clauses of SCR-ELEC-01 and DLG-ELEC-01 |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-28 | The page: four kinds of proto board, parts on their holes and joined holes (#119) |
| 2 | 2026-12-30 | Wires, solder bridges, strip cuts, the underside, open and extra connections, and the next connection (#127) |
| 3 | 2026-12-30 | The switcher over the board (#128) |
| 4 | 2027-01-01 | Promote (#129) |
| 5 | 2027-01-02 | Show as breadboard, on [its own page](show-as-breadboard.md) (#133) |
