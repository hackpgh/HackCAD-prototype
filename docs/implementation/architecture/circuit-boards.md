---
title: Circuit boards
---

# Circuit boards

How a circuit board with one or two copper layers is drawn in HackCAD, checked and made into a 3D body, as the code on `main` is built (#116).
It implements R-ELEC-008 (outline, layers and footprints), R-ELEC-009 (rules from the milling bit), R-ELEC-010 (traces and design check) and
R-ELEC-011 (the board as a body) on the dialog DLG-ELEC-01 and the page SCR-ELEC-02, for A-ELEC-1. Which pins belong together is
kept by [the project netlist](electronics.md).

## What a member can do

- **Board** in the toolbar of an electronics project asks how the board is to be made. "Draw a board here" is described on this page, **Proto board** on [its own](proto-boards.md). **Game controller** is a [ready board](route-assist.md#the-game-controller). **Link a KiCad file** takes a board [from KiCad](kicad-link.md).
- The page of the board lies over the 3D view. The properties beside it start with width, height, corner radius, thickness and the number of
  copper layers. The outline may also be a closed profile of a sketch; what is cut out of it is cut out of the board. What is
  selected, and the result of the check, is scrolled into view there.
- **Parts** come from the shelves Boards, Components, Controls and Power of the library. A connector that is dropped by the edge turns its opening
  outward. A dragged part lines up with the middle of others. R turns a part, F puts it on the other side.
- **Route** draws a trace by clicks from pad to pad, with the bends on half millimetres; V changes the side with a via. A trace can only
  end on copper of its own net. Ended on a pin of no net, it is not drawn before "Connect and finish" is clicked.
- Dashed blue lines show what is still to be connected, and the panel counts it: "Connections made 3 / 12".
- Copper that joins what the circuit keeps apart has a red outline and "⚠ Extra connection", such as a trace whose connection was removed on the breadboard. The trace stays until
  somebody deletes it. The [switcher](circuit-views.md) at the top left shows the same circuit as a breadboard or a schematic.
- **Assist** finds the traces of a net by itself, and **Tidy routing** draws the loose ones anew ([Route assist](route-assist.md)).
- **Make jumper** (J) bridges a place that no trace can pass with a wire ([Promote and jumpers](promote-and-jumpers.md)).
- **Rules** says how wide traces and gaps must be. "Change bit" asks for the kind of bit and its depth, and the smallest values are worked out from it.
- **Design check** lists every fault in one sentence with the measured and the needed value. A click on it zooms to the place.
- **Board to 3D** goes back to the model, where the board is a part named Board with its holes and a plain body for each component.

## How the parts fit together

```mermaid
flowchart TD
  lib["data/library/*.json<br/><small>member electronic: pads, holes, outline, height</small>"] --> placed["placed.h<br/><small>footprints where they lie</small>"]
  layout["layout of the type milled<br/><small>board.h: size, traces, vias, holes, bit</small>"] --> placed
  netlist["netlist"] --> copper["copper.h<br/><small>what touches, airwires</small>"]
  placed --> copper --> check["board_check.h"]
  layout --> rules["rules.h<br/><small>from the bit</small>"] --> check
  layout --> form["board_form.h<br/><small>the common form</small>"]
  placed --> form --> steps["model_board.h<br/><small>steps board, board_component</small>"] --> solid["the 3D bodies"]
  copper --> views["views board, board_check,<br/>trace_preview, spot_preview"]
  check --> views --> page["BoardMode, BoardPage,<br/>BoardPaper, BoardPanel"]
  page -->|"commands"| layout
```

| File | What it does |
|---|---|
| `src/core/electronics/board.h` | What the document keeps of a milled board, and its JSON |
| `src/core/electronics/board_shape.h` | The outline: a rectangle, or the one closed profile of a sketch |
| `src/core/electronics/placed.h`, `flat.h` | Footprints on the board, and distances between flat shapes |
| `src/core/electronics/copper.h` | Pads, vias and traces, what they join and the airwires |
| `src/core/electronics/rules.h`, `board_check.h` | The smallest width and clearance, and the design check |
| `src/core/electronics/board_form.h`, `src/core/eval/model_board.h` | The common form of a board and the steps that make its bodies |
| `src/core/electronics/board_commands.cpp`, `board_views.cpp` | Commands and views |
| `src/core/library/electronic.h` | The member `electronic` of a library file |
| `src/shell/add_board_dialog.h` | How to make the board (DLG-ELEC-01) |
| `src/shell/board_mode.h`, `board_page.h`, `board_paper.h` | The tools, the page and the drawing on it |
| `src/shell/board_mode_edit.cpp` | The fixes of the check, previews, commands and context menus of the board |
| `src/shell/board_paper_draw.cpp`, `board_paper_input.cpp` | Painting a board to mill; mouse, wheel and keys, and what is under the pointer |
| `src/shell/board_panel.h`, `board_rules_fields.h`, `board_words.h` | The settings, the rules, and the faults in words |

## What the document keeps

All of it lies in the layout of the type `milled` (M-ELEC-2), in mm from the middle of the board, seen from the top, x to the right and y up. The
bottom side is written in the same direction, so nothing is mirrored before it is drawn or milled.

- Size, corner radius or the sketch of the outline, copper layers and thickness. With one layer the copper is on the **bottom**, so parts with
  legs stand on the bare side and are soldered below.
- For each part its place, turn and side, and a height when somebody typed one. A part is placed by the middle of its body, a control by the
  middle of its shaft or lever.
- `traces`, `vias`, `holes` and `keep_outs` with IDs that are not used again: `trace-4`, `via-2`, `drill-1`, `keepout-1`.
- The bit, and a width or clearance only when it was typed.

A milled layout of an older file has none of this; it opens as before and has no 3D body until its size is set.

## Commands and views

Each change is one command and one Undo. All take the ID of the `layout`.

| Command | What it does |
|---|---|
| `add_layout` with `type` `milled` | A board with its size or the sketch of its outline, its copper and thickness; also the part Board |
| `set_board` | Size, corner, outline, copper layers, thickness |
| `place_on_board`, `take_off_board` | Puts a part of the netlist, or a new one from the library, on the board or moves it; takes it off, but not out of the circuit |
| `add_trace`, `change_trace`, `lock_traces` | A trace with its bends, and with `via` when it goes on on the other side; new points, a moved piece, width or side; the lock |
| `add_via`, `add_board_hole`, `change_board_hole`, `add_keep_out` | Vias, mounting holes and areas without copper |
| `delete_board_items` | Traces, vias, holes and areas by ID, or all copper of a net |
| `set_board_rules` | The bit, the width and the clearance |

The view `board` gives the page all that it draws, `board_check` the faults. `trace_preview` and `spot_preview` say what a trace or a part would
be where the pointer is, without changing anything.

## Width and clearance

A V-bit cuts as wide as its tip + 2 × depth × tan(half its angle), an end mill as wide as it is. The smallest clearance and the smallest width are
twice that, at least 0.4 mm, rounded up to 0.05 mm; a new trace starts at 0.6 mm or the smallest width. A 30° bit with a 0.1 mm tip, 0.1 mm deep,
gives 0.6 and 0.4 mm. Without a bit the same numbers stand there as "not checked".

A smaller value is refused with `below_bit_minimum`. When a new bit cannot make a typed value, the smallest one counts instead. Traces that are
there keep their width, and the design check lists those that are too thin.

## The design check

| Kind | When |
|---|---|
| `clearance` | Copper of two nets on one side is closer than the clearance |
| `trace_width` | A trace is thinner than the smallest width |
| `hole_to_edge`, `hole_to_hole` | A hole is closer than 1 mm to the edge or 0.5 mm to another hole |
| `beyond_outline` | A part or a pad is outside the board |
| `parts_overlap` | Two parts lie on each other on the same side |
| `keep_out` | Copper is in an area that must stay free |
| `hole_in_copper` | A hole without copper goes through a trace, a via or a pad |
| `no_copper` | A part with flat pads sits on a side that has no copper |

Open connections are counted on their own and are no errors. The check works in the background and stops when the board changes.

## The 3D body

The body is made from one common form (R-ELEC-011 C1): outline, thickness, holes, and for each component its outline, height, ports and whether it
gets warm. It has no traces, so drawing one does not work the model out again. `typed_form()` makes the same form for a board that somebody has;
no window uses it yet. A board [linked from KiCad](kicad-link.md) gives this form too.

The plate is the step `board`, each component a `board_component`, a plain block in its outline. Faces are named after the piece of the outline
or the hole, such as `board-1/drill-2/side`, so a joint or a sketch on them stays when the board changes. A component whose height
nobody knows is 1 mm high, and the panel asks for it.

## Where the sizes come from

All were read on 2026-12-28 from papers of the maker; no footprint library was copied. The source also stands in the details of each part.

| Part | Source |
|---|---|
| Arduino Nano | Arduino, data sheet A000005, pages 9 and 11 |
| Raspberry Pi Pico | Raspberry Pi, Pico data sheet, pages 4 to 7 |
| Raspberry Pi Zero 2 W | Raspberry Pi, mechanical drawing; names of the pins from the gpiozero library (BSD licence) |
| USB-C socket, power only | GCT, drawing USB4125, revision A6 |
| Barrel jack | Same Sky, data sheet PJ-102AH, 2024-09-12 |
| Battery plug, 2 pins | JST, PH catalogue, pages 49 and 50, B2B-PH-K-S |
| Potentiometer | Bourns, data sheet PTV09A-4 with a shaft of 15 mm |
| Slide switch, push button | E-Switch, data sheets EG1218 and TL1150 |
| Analog stick | ALPS, catalogue page RKJXV122400R |
| LED, photoresistor | Kingbright, WP7113ID; Advanced Photonix, PDV-P8103 |
| Resistor | Vishay, data sheet SFR25, size 0207, 2025-02-11 |

A mounting hole starts as the close hole for an M3 screw, 3.2 mm, from the same table as the holes of the Hole tool ([Holes](holes.md)).

These values are HackCAD's own, and no paper backs them:

- the size of the copper ring round every hole;
- holes of 0.9 mm for the LED, photoresistor and resistor, and of 1.0 mm for the Nano and the Pi Zero;
- 10.16 mm between the holes of a resistor;
- 12.6 mm as the height of the Nano, which is the total less 6 mm of pin, and the thickness of the Pi Zero;
- a via with a hole of 0.9 mm in 2 mm of copper, a new board of 100 × 60 mm with corners of 3 mm;
- the numbers that stand in "Change bit" at first: 30°, tip 0.1, end mill 0.8, depth 0.1 mm.

## Known limits

- **Nothing was milled, soldered or held against a real part.** Print the board or measure the parts before copper is cut.
- **A copper fill and a print of the board** are not built. [Mill this board](board-milling.md#a-board-drawn-in-hackcad) makes the job for the machine.
- **Traces stay when a part moves**, and the airwire comes back. Stretching is a later issue (#132); [Assist](route-assist.md) can make the connection again.
- **The bit is typed at the board.** It is not taken from a machine or a list of tools.
- **The USB-C socket gives a design error.** Its pads are 0.29 to 0.45 mm apart, and common bits need 0.40 mm. That is true, not a fault of the check.
- **Two heights are unknown**, those of the Pico and the Pi Zero, because they depend on the headers. The panel asks.
- **Keep-out areas are rectangles in the window**, and a via is moved by deleting it and setting it again.
- The maker of the analog stick does not say which contacts of its switch are joined. Check them with a meter.
- The outline of a bought board waits on its card in the dialog.

## Tests

| Test | Covers |
|---|---|
| `tests/core/board_test.cpp` | `board.*`: R-ELEC-008; `board_rules.*`: R-ELEC-009; `board_traces.*` and `board_check.*`: R-ELEC-010; `board_solid.*`: R-ELEC-011 |
| `tests/core/library/electronic_test.cpp` | The member `electronic`, broken files, and the source and pads of the 13 parts |
| `tests/shell/viewport_board_test.cpp` | The dialog, page and panel with the mouse and the keyboard, also at 200 % |
| `tests/shell/screens/dlg_add_board.cpp`, `elec_board.cpp` | The clauses of DLG-ELEC-01 and SCR-ELEC-02 |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-28 | The page: boards drawn here, their rules, check and body, and 13 electronic parts (#116) |
| 2 | 2026-12-28 | Proto board can be picked in the dialog and has its own page (#119) |
| 3 | 2026-12-30 | Extra connections of copper; the switcher over the board (#128) |
| 4 | 2026-12-31 | Assist, Tidy routing and the card Game controller, on [their own page](route-assist.md) (#118) |
| 5 | 2026-12-31 | Link a KiCad file can be picked, on [its own page](kicad-link.md) (#117) |
| 6 | 2026-12-31 | Mill this board and the marks of narrow gaps (#125) |
| 7 | 2027-01-01 | Jumpers, on [their own page](promote-and-jumpers.md) (#129) |
