---
title: The wiring list and the pin map
---

# The wiring list and the pin map

How the wires between separate parts are listed and measured, and how the pins of a controller are given to parts, as the code on `main` is built (#120).
It implements R-ELEC-031 (wiring list with lengths), R-ELEC-032 (pin map, presets and the automatic ADC) and R-ELEC-033 (paste a pin list, Arduino header) on
the pages SCR-ELEC-06 and SCR-ELEC-07, for A-ELEC-1. Both are views of [the project netlist](electronics.md): the circuit is the only truth, and nothing here
keeps a second list of connections.

## What a member can do

- **Wiring**, in the Electronics tools, shows a table under the model with every connection between two separate parts of the model: from, to, net, length and
  length with spare. A connection made on a [circuit board](circuit-boards.md) or [proto board](proto-boards.md) is not in it, because no loose wire is needed.
- Clicking a pin in the model and then where it goes adds a row and the connection. **New connection** in the panel does the same from two lists, without a mouse.
  Pins that stand close together ask which one is meant.
- The wires are thin lines in the colour of their net. **Show wires** hides them. They are never exported and never count as a collision.
- **Length** takes a typed length, marked "typed" in the table. **Work the length out** goes back to the measured one.
- **Delete connection**, or the Delete key, takes the row and its connection out of the circuit.
- The [parts list](bill-of-materials.md) has the wires by colour of their net, each 10 % longer and rounded up to the next 10 mm: in the window of Print BOM, on paper, in the PDF and in the CSV file. Export by process writes them as `wiring-list.csv`.
- **Paste pin list** reads connections from the clipboard, one per line, and shows for each line what it makes or why it cannot be used. Only the good lines are
  added, as one step of Undo.
- **Pin map** lists the pins of a controller: what each can do, what it is wired to and its name in a program. The lists offer only pins that are free and can do it.
- A **preset**, "2-axis stepper controller" or "Emulator controls", connects all parts it names in one step. When a part is missing, it says which and changes nothing.
- An analog part on a controller without a free analog pin gets an ADC module over I²C. A note says so, with **Undo**.
- **Export as Arduino header** saves `<project>_pins.h` with one `#define` for each pin in use.

## How it is built

```mermaid
flowchart LR
  lib["library parts<br/><small>what each pin can do and needs</small>"] --> book["pins.h<br/><small>PinBook</small>"]
  net["netlist"] --> book
  book --> assign["pin_assign.h, presets.h<br/><small>which pin, the ADC</small>"]
  assign --> cmd["commands"]
  text["pasted text"] --> list["pin_list.h"] --> cmd
  cmd --> net
  net --> wires["wire_list.h<br/><small>rows</small>"]
  model["model and joints"] --> length["wire_length.h, wire_travel.h"] --> wires
  wires --> table["Wiring, parts list,<br/>wiring-list.csv"]
  book --> map["Pin map, Arduino header"]
```

| File | What it does |
|---|---|
| `src/core/electronics/model_parts.h` | Which bodies of the model are parts of the circuit, and where their pins are |
| `src/core/electronics/wire_list.h` | The rows, from the netlist less what the boards make; the parts list and the CSV file |
| `src/core/electronics/wire_length.h`, `wire_travel.h` | The way along the faces of a body, and the longest distance while joints move |
| `src/core/electronics/pins.h` | What each pin can do, what a part needs, who uses it, and the words for a refusal |
| `src/core/electronics/pin_assign.h`, `presets.h` | Giving a pin, the ADC, and the presets of `data/presets` |
| `src/core/electronics/pin_list.h`, `pin_names.h` | The pasted text, and the names and the header |
| `src/core/electronics/pin_commands.cpp`, `wiring_commands.cpp`, `wiring_views.cpp` | Commands and views |
| `src/shell/circuit_tool.h`, `table_below.h`, `preset_row.h` | What Wiring and Pin map have in common |
| `src/shell/wiring_mode.h`, `wiring_panel.h`, `loose_wires.h`, `paste_pins_dialog.h` | Wiring |
| `src/shell/pin_map_mode.h`, `pin_map_panel.h`, `pin_words.h` | Pin map |

The document keeps two optional things: `wires`, with the two pins and a typed length, and `names`, the names in code that a member changed. A library part placed in the
model carries the designator of its part of the circuit in `body`. Older projects have none of these and open unchanged.

## The length of a wire

1. Both pins on faces of one body: the shortest way along its faces, plus 20 mm at each end.
2. Otherwise the straight line, plus 20 mm at each end.
3. When joints move one end, the straight line where it is longest over the whole travel, plus 20 mm at each end. Turns are tried every 5°, slides in twelfths. A slide
   without a limit is taken as it stands, and the row says which joint has none.

A pin that is not in the model has no length; the panel says how many rows lack one. The faces are taken as triangles, so a way round a cylinder is up to 3 % too long. A body of more
than 200 000 triangles is measured straight.

## What the pins can do

A wrong pin can damage a board, so each ability comes from the maker's papers and nothing else. All were read on 2026-12-30.

| Controller | Read from |
|---|---|
| Arduino Nano | Arduino's data sheet and pinout drawing of A000005, ATmega328P data sheet |
| ESP32 DevKitC V4 | Espressif's user guide of the board, ESP32 data sheet v5.3, ESP-IDF pages on GPIO and ADC |
| ESP32-C3 DevKitM-1 | Espressif's user guide of the board, ESP32-C3 data sheet |
| Raspberry Pi Pico | Pico data sheet release 22, RP2040 data sheet table 2 |
| Raspberry Pi Zero 2 W | GPIO pages of the Raspberry Pi documentation, its mechanical drawing |

Left out because the papers read do not confirm it:

- interrupts of the Raspberry Pi Pico and of the Raspberry Pi Zero 2 W;
- GPIO 5 of the ESP32-C3 as an analog input: Espressif writes that this converter does not work in some revisions of the chip;
- which pins carry SPI. No part of the library asks for it yet, so it is not listed at all;
- which contacts of the switch in the analog stick are joined, so a preset leaves that button free;
- the order of the wires at the start of an LED strip, and which terminal of the N20 motor turns it which way.

Pins with a limit carry a note, such as "it is read when the board starts", and are offered last. Pins that the module needs itself are never offered. Each library part names its
sources in its details.

## Commands and views

| Command | What it does |
|---|---|
| `connect_wire` | Joins two pins of parts in the model; `keep` as in `connect_pins`. A pin that cannot do what the other needs is refused with those that fit |
| `delete_loose_wire` | Takes one wire and its connection away; the other wires of the net stay |
| `set_wire_length` | A typed length in mm, or `null` for the measured one |
| `assign_pin` | Gives a pin of a controller to a pin of a part, or takes it away. Another pin than before is one step of Undo. Adds an ADC when it has to |
| `name_pin` | The name in code. It becomes capital letters, digits and `_`; "2nd led" becomes `PIN_2ND_LED`; empty goes back to the name that is worked out |
| `apply_preset` | All connections of a preset for a controller, or none |
| `add_pin_list` | The good lines of a pasted list, or those named in `lines` |

The views are `wiring_list`, `pin_map`, `presets`, `pin_list_preview` and `pin_header`.

A preset is a file in `data/presets`: the parts it needs and, for each controller, the pin of each signal. A pin that is in use is left alone and another that fits is taken.
A test applies every preset on every controller that has pins for it and checks each pin's ability and that no pin is used twice.

## Pasted text

It is untrusted. More than 64 KB or 1000 lines is refused as a whole. A line longer than 500 letters, a net name longer than 64, a part or pin the project
does not have, a pin given twice, a pin that cannot do it, and a line that would join two named nets are refused each with its own reason, such as "No part called
ESP23. Did you mean ESP32?". 1000 lines on a circuit of 1200 parts took 1.1 s (Apple M5 Pro).

## The Arduino header

One `#define NAME number` for each pin in use, sorted by name, with include guards and the name of the project in a comment, from which `*/` and line breaks are taken out. Names are
always valid in C++. Two equal names stop the export and both rows are red. A test compiles the header with the compiler of the project against a small stand-in for `Arduino.h`.

## Known limits

- **Short circuits and a supply voltage on a signal pin are not checked**, here or in Design check. How a cable runs, free or in a chain, is on [Safety checks and cables](safety-checks.md).
- **A pin with a maker's note can still be chosen**; the note is shown.
- **LED strips and 3.3 V**: the data sheet of the WS2812B asks for 3.5 V of signal at a supply of 5 V. A controller of 3.3 V is a little below; many strips work, but nothing in HackCAD warns.
- **Pins are not picked on the drawing of a board** in Pin map, only in the table and lists.
- **"To route" counts boards only.** Wires in the model are made by drawing them.
- **A part that stands in the model cannot also be on a board**, and the other way round.
- **Adding a part from the library ends the tool.** Wiring and Pin map have to be opened again.
- **On an ESP32 the pins for I²C are any free pair**, which may not be the ones a sketch uses by itself. Name them in `Wire.begin`.
- **Relays switch mains in many projects.** HackCAD does not check that wiring.
- **Not tried by hand**, and nothing was wired from a list or run on a real board.

## Tests

| Test | Covers |
|---|---|
| `tests/core/circuit/wiring_list_test.cpp`, `wire_length_test.cpp` | R-ELEC-031 TC-1 and TC-2; ways over the edges of a box and round a cylinder; typed lengths, slides without a limit, the CSV file |
| `tests/core/circuit/` pin map and presets | R-ELEC-032 TC-1 and TC-2; every preset on every controller free of conflicts; the ADC, also for a second analog part |
| `tests/core/circuit/` pin list and header | R-ELEC-033 TC-1 and TC-2; harmful, huge and near-miss lines; the header compiled |
| `tests/shell/viewport_wiring_test.cpp` | R-ELEC-031 TC-3 and R-ELEC-033 TC-3 with the mouse and keyboard; a preset without its parts |
| `tests/shell/viewport_pin_map_test.cpp` | R-ELEC-032 TC-3; a pin that does not fit; names and the header; no controller |
| `tests/shell/screens/elec_wiring.cpp`, `elec_pin_map.cpp` | The clauses of SCR-ELEC-06 and SCR-ELEC-07 |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The page: the wiring list, lengths, the pin map, presets, the ADC, pasting and the Arduino header (#120) |
| 2 | 2026-12-31 | Cables, and what is not checked (#123) |
