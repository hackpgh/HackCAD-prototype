---
title: The project netlist and the circuit file
---

# The project netlist and the circuit file

How an electronics project keeps its circuit, and how the circuit becomes a file for HackBench, as the code on `main` is built (#115).
It implements R-ELEC-001 (the project netlist) and R-ELEC-002 (circuit export) for A-ELEC-1 and A-XCH-1, keeping parts and nets as M-ELEC-1. The netlist
is drawn on [breadboards and other proto boards](proto-boards.md) and on [circuit boards](circuit-boards.md); the wires between separate parts and the pins of a
controller are on [the wiring list and the pin map](wiring.md).

## What the document keeps

The netlist and the layouts are two optional keys of the project document, `netlist` and `layouts`. A document without them is a
document of an older HackCAD, which opens unchanged and is written without them, so the format version stays as it was (A-DOC-1).

```mermaid
flowchart LR
  cmd["add_layout, add_electronic_part,<br/>delete_electronic_part, add_net,<br/>add_to_net, connect_pins"] --> doc["Document:<br/>netlist, layouts"]
  doc --> view["view netlist"]
  doc --> file["hc_export_circuit()"]
  file --> json[".json for HackBench"]
```

| Part of the document | Holds |
|---|---|
| `netlist` | `id` (`netlist-1`), `parts` and `nets`. At most one per project: the first layout or the first part makes it, empty (R-ELEC-001 C1). |
| a part | `designator` (`R1`), `prefix` (`R`), `library`, `value`, `pins` (number, name, role) and `ratings`, of which an unknown one is `null` (C2) |
| a net | `id` (`net-3`, never reused), `name` (empty for a net nobody named, shown as `N3`), `role` (`supply`, `ground` or `signal`) and `pins` such as `U1.D9` (C3) |
| `layouts` | each with `id`, `type` (`breadboard-full`, `breadboard-half`, `breadboard-mini`, `perfboard`, `stripboard`, `buspattern`, `milled`), the `netlist` it shows, `columns` and `rows` of a proto board or `width` and `height` in mm of a milled board with [all that is drawn on it](circuit-boards.md), and its `placements`, `wires`, `bridges` and `cuts`; `rails` has the net of each power rail |
| in `netlist` | `wires`, those drawn between parts of the model with a typed length, and `names`, the names in code that a member changed; `body` on a part that stands in the model ([wiring](wiring.md)) |

Everything a newer HackCAD writes that this one does not know is kept as it was read, on the netlist, each part, net, layout,
placement, wire and bridge.

The code is in `src/core/electronics/`: `netlist.cpp` (the netlist, its rules and its JSON), `layout.cpp` (the board types and their
sizes), `commands.cpp`, `views.cpp` and `circuit_export.cpp`; `src/core/hc_circuit.cpp` is the C function. The module `electronics` is
one line in `src/core/modules.cpp`.

## Commands

Each change is one command, so one Undo (C8).

| Command | Arguments | What it does |
|---|---|---|
| `add_layout` | `type`; `columns` and `rows` for a perfboard, stripboard or bus-pattern board; `width` and `height`, or `sketch`, for a milled board, with `corner`, `copper` and `thickness` | A layout of the project's netlist, which it makes when there is none. Breadboards have their size: full 63 × 10, half 30 × 10, mini 17 × 10. A milled board also gets a part with [its body](circuit-boards.md). |
| `add_electronic_part` | `library`, `prefix`, `pins`; optional `value`, `ratings` | A part numbered with its prefix and the lowest free number: R1, R2, then R1 again after R1 is deleted (C4) |
| `set_part_value` | `part`, `value` | The value, such as `220 Ω`; empty takes it away. |
| `delete_electronic_part` | `part` | Takes its pins off their nets and the part off every layout. A net nobody named goes when it has no pins left; a named net stays (C9). |
| `add_net` | `pins`; optional `name`, `role` (default `signal`) | A net. A net without a name needs a pin. |
| `add_to_net` | `net`, `pin` | Puts a pin that is on no net onto a net |
| `connect_pins` | `from`, `to`; optional `keep` | Joins two pins: a new net when neither is on one, the other's net when one is, and the two nets merged when both are (C6) |

The commands for [proto boards](proto-boards.md), [milled boards](circuit-boards.md) and [loose wires and pins](wiring.md) stand on their pages.

On a milled board the copper follows the nets: it goes with a net that goes, and takes the other's ID when two are merged.

A merged net keeps the older net's ID, and its place in the list; it keeps the name when one of the nets has one. When both have one,
`connect_pins` refuses with `net_name_conflict: connecting A to B would join the nets 5V and GND; say which name to keep.` unless `keep`
names one of them (C7). A pin that is on a net already is refused with the net it is on, such as "The pin S1.1 is already on the net
D2".

## The view `netlist`

`hc_query("netlist")` gives the netlist as the window and the tests read it: `netlist` (its ID or `null`), `electronics` (whether the
project is one: of the type Electronics, with the tool set, or with a netlist), the parts, the nets with the name they show and their
`connections`, the total `connections` and the layouts with their type's name. A net of n pins has n − 1 connections, an empty one 0
(C5).

## Files from outside

A project file is untrusted, and so is its netlist. Reading it refuses the whole file, with the reason, when the netlist or a layout
breaks a rule, before anything is built from it:

- more than 10 000 parts, 50 000 nets, 1 000 pins on a part, 100 layouts, 100 000 things on a layout or 1 000 holes in a row or column;
- a name or value longer than 64 characters, a prefix that is not 1 to 8 letters, a designator that is not its prefix and a number, or
  a designator used twice;
- a pin number used twice on a part, a net that names a pin no part has, a pin on two nets, a net ID or name used twice, or an ID that
  does not fit `lastNumbers`;
- a layout of a type this HackCAD does not know, or one that names another netlist than the project's.

## The circuit file

`hc_export_circuit(context, path)` writes the circuit as UTF-8 JSON with the keys in alphabetical order, so `format` comes first:
`format` ("hackcad-circuit"), `layouts`, `nets`, `parts`, `version` (1) (R-ELEC-002 C1). Parts have their designator, library, value,
pins and ratings with every key, an unknown one as `null` (C2, C4); nets their ID, name, role and pins (C2); and each proto-board
layout its type, columns, rows, placements, wires, bridges and cuts (C3). A milled board is not a proto board and is left out. Lists
keep the order of the document and numbers are written the same on every computer, so the same circuit gives the same bytes (C5).

With no parts the export is refused with `nothing_to_export: the circuit has no parts yet.` and no file is written (C6); otherwise the
file is replaced whole or not at all, as every file HackCAD writes.

## In the window

`CircuitExportMode` (`src/shell/circuit_export_mode.cpp`) puts "Export circuit…" in the File menu and "Export circuit" in the search of
an electronics project only. While the netlist has no parts both are grey and say "The circuit has no parts yet."; otherwise they ask
where to save the `.json` file, in the project's folder, and show the core's reason when it could not be written. On the page of
a proto board it is in the menu of the right mouse button too.

## Tests

| Test | Covers |
|---|---|
| `tests/core/netlist_test.cpp` | R-ELEC-001 TC-1 to TC-4 with the night-light circuit of `tests/core/night_light.h`; the view; refusals of each command; a netlist kept through the document text; older documents without one; broken and huge netlists refused |
| `tests/core/circuit_export_test.cpp` | R-ELEC-002 TC-1 and TC-2: the night light wired on a half breadboard, the same bytes after saving and opening, `nothing_to_export` with no file, through the C interface |
| `tests/shell/circuit_export_mode_test.cpp` | Export circuit only in an electronics project, grey with its reason, and the file where the member chose |
| `tests/core/walks/electronics.h`, `tests/core/examples/electronics.h` | Every command in the random walk of 500 changes, undone and done again, and in the examples |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The entity that the netlist keeps (audit, #402) |
| 2 | 2026-12-30 | Loose wires, names in code and the body of a part (#120) |
| 3 | 2026-12-30 | A trace stays when its net goes (#128) |
