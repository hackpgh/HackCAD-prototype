---
title: Three views of the circuit and the schematic
---

# Three views of the circuit and the schematic

How Board, Breadboard and Schematic show one circuit, how a click goes across them, and how the schematic is drawn, as the code on `main` is built (#128).
It implements R-ELEC-014 (three views of one netlist) and R-ELEC-015 (first schematic) on the pages SCR-ELEC-01 to SCR-ELEC-03, for A-ELEC-1 and UXR-ELEC-001.
[The project netlist](electronics.md) is the only truth. No view keeps a copy: each is read again from the core when the project changes.

## What a member can do

- **Board · Breadboard · Schematic** at the top left change the view. Each has its name and one line that says what it is for. The button of a view that is shown has a line in the accent colour. A click shows that view alone. Where a single view is very low, such as over the table of the pin map at 200 percent, the line of words is left out so that the drawing keeps its room; pointing at the button still shows it.
- **Split** puts a second view beside the first. The circuit is changed on one board only. **Edit here** over the other board changes which.
- A click on a part, a pin, a wire, a hole or a net lights it up in every open view and in the model tree. The panel **Circuit** lists its pins with their nets and where it sits,
  and says when a board does not have it: "Board: D1 is not on this board". Esc takes the light away.
- A view without a board of its kind offers **Add board**.
- What a board still lacks is a dashed line. Copper or a wire that joins what the circuit keeps apart has a red outline and the words "Extra connection". Nothing is rewired by itself.
- The **schematic** can be read, moved and zoomed, not changed. A key or a tool that would change it says where to do it instead. Tab goes from part to part and reads it aloud.

## Limits

- Symbols cannot be moved, and there is no choice of IEC symbols and no Tidy layout (R-ELEC-046, #133). "Show as breadboard" is not offered yet (R-ELEC-045, #133).
- Which board of a kind was open last is remembered until the project is closed; after that the newest is shown.
- Placing a part while the schematic is shown brings the last board back. The pin map can be opened from the schematic: it is a tool of its own that changes the circuit.
- The drawing is not printed or exported.

## How it is built

```mermaid
flowchart LR
  net["netlist"] --> place["schematic_place.h<br/><small>where symbols go</small>"]
  lib["library parts<br/><small>electronic.symbol</small>"] --> sym["schematic_symbols.h"] --> place
  place --> route["schematic_route.h<br/><small>lines and dots</small>"] --> view["view schematic"]
  net --> boards["views board, proto_board<br/><small>open and extra connections</small>"]
  view --> paper["SchematicPaper"]
  boards --> bp["BoardPaper"]
  mark["CircuitMark<br/><small>one part, net or connection</small>"] --> paper & bp & tree["model tree"] & panel["CircuitPanel"]
```

`BoardMode` holds one `CircuitMark` and hands it to every view; a view tells what was clicked and never lights anything by itself. When the project changes, a mark whose part or net is gone is
dropped. The views `schematic`, `board` and `proto_board` are read apart from the window, so a large circuit does not hold it up.

### The drawing cannot be misread

These rules are held by the way lines are laid and are proved in `schematic_test.cpp` on 300 random circuits, by reading the lines, dots and names back into a netlist without looking at the
circuit:

- Every part is there once, and every pin of every net exactly once.
- Two nets never share a piece of a line, a bend, an end or a dot. Lines of two nets meet only where both go straight through at right angles.
- Three ends of one net meet in a dot. Four never do: the fourth joins a step further on.
- No line runs through a symbol, and no name lies on another name, a symbol or a line.
- Two nets that would be shown with the same name are told apart: the second gets "(2)".

### Where things go

- A part takes its place among the parts before it in the netlist, near those it is connected to. So a part that is added moves none. Taking one connection away moved 14 % of the parts on
  average in random circuits. A name longer than five letters on a pin that had none can make the room of a part wider and move parts near it.
- All sums are in whole units and every choice between equals has a fixed order, so the drawing is the same on every system. A test holds one drawing to a fixed sum.
- A supply and a ground are never lines: each pin has its own mark. A net of 2 to 8 pins is drawn as lines when a way of reasonable length is found for all of it, otherwise every pin has a
  flag with the name.
- After 500 parts the rest stand in rows with names only. A circuit of more than 100,000 pins is not drawn, and a sentence says so. 200 parts took 66 ms and 3000 took 113 ms on one Mac.

## Symbols and their source

The symbols follow IEEE Std 315-1975 (ANSI Y32.2-1975, reaffirmed 1993, [DOI 10.1109/IEEESTD.1993.93397](https://doi.org/10.1109/IEEESTD.1993.93397)). The standard was not read itself: the
[redrawings by Michel Bakni on Wikimedia Commons](<https://commons.wikimedia.org/wiki/File:IEEE_315-1975_(1993)_2.1.1.a.svg>), which name clause and page, were looked at (checked 2026-12-30). IEEE lists the
standard as inactive since 2019-11-07, without a replacement, according to [Wikipedia, "Electronic symbol"](https://en.wikipedia.org/wiki/Electronic_symbol) (checked 2026-12-30).

| Drawn | Clause, page |
|---|---|
| Resistor | 2.1.1.a, p. 20 |
| Potentiometer: resistor with adjustable contact | 2.1.3.a, p. 20 |
| Photoresistor: two arrows towards a resistor, no circle | 2.1.13, p. 23 |
| LED | 8.5.4.2, p. 119 |
| Pushbutton | item 57, p. 59 |
| Changeover contact | item 50, p. 58 |
| Ground | item 75, p. 50 |
| Lines that cross, and lines that join with a dot | items 11 to 16, p. 40 and 41 |
| Pin that is on no net | item 44, p. 45 |

**Not confirmed** in these sources, and drawn as is usual: the circle with an M for a motor, the bar of a supply, the dashed frame of the housing of a potentiometer, the shape of the flag
round the name of a net, and the size of a dot.

A part of the library names its symbol in `electronic.symbol`. A part without one is a box with its pins by name.

## Differences between boards

- A connection added or removed on one board changes the netlist and nothing on any other board.
- Open and extra connections of a milled board follow from the copper that touches, not from the net a trace was drawn for. When its net goes, a trace stays, on no net, and has its net again
  as soon as the pins are joined again. Before #128 the traces of other boards were deleted with the net.
- Deleting a part from the circuit still removes the traces of the nets that go with it.

## Tests

| Test | What it proves |
|---|---|
| `tests/core/schematic_test.cpp` | R-ELEC-015 TC-1 and TC-2; the rules above on 300 random circuits; 200 parts and the largest circuits |
| `tests/core/view_differences_test.cpp` | R-ELEC-014 TC-1; a trace that outlives its net |
| `tests/shell/viewport_circuit_views_test.cpp` | R-ELEC-014 TC-2 and R-ELEC-015 TC-3 with the mouse and keyboard, at 100 and 200 percent |
| `tests/shell/screens/elec_schematic.cpp` | The clauses of SCR-ELEC-03 |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The page: the switcher, Split, the light across views, the schematic with its symbols and rules, extra copper (#128) |
