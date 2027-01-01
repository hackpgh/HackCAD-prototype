---
title: Milling a circuit board
---

# Milling a circuit board

How HackCAD turns the copper, holes and outline of a circuit board into a [machining job](machining-jobs.md), as the code is built (#100). It implements R-CAM-035 and
R-CAM-036 on the screens DLG-CAM-07 and SCR-CAM-05. A board is an ordinary job: its paths, [simulation](toolpath-simulation.md) and [G-code](g-code.md) are the ones of every
other job.

!!! warning "Nobody has milled a board with it"
    The paths are checked by calculation on random copper. No machine has cut one. Try the first board on a scrap of copper-clad material, with the whole blank lying flat: 0.05 mm of height
    already changes the width of the cut. Test with a meter that no nets touch before you put power on a board.

!!! danger "The dust of circuit board is harmful"
    Milling it makes fine glass dust. Use dust extraction and a fitting dust mask, and do not blow or sweep the dust off. The import, the isolation and the setup sheet say so too. The words
    are general, because no source with limits was at hand.

## What a member can do

1. **Import copper layers** in the CAM toolbar opens a panel beside the view. It takes an SVG or DXF file each for the top copper, the bottom copper, the holes and the board outline. The outline and one side of copper are enough.
2. The panel says how large the board is, how many pieces of copper each side has and which holes there are, before anything is made. A size that is off by 25.4 shows a wrong unit.
   A picture shows one side as seen from above. Compare it with your drawing: a mirrored bottom is waste.
3. **Make the job** puts the board into the project as a part and plans the cuts. The panel of the isolation opens.
4. That panel changes the bit, depth, passes, overlap and speeds, and lists every **narrow gap** between two nets that the bit cannot enter. A click on one shows it in the view.
   Below stands what a calculation cannot know: whether the blank is flat, the tip and the zero are right, and the files match the drawing.
5. **Simulate** and **Post G-code** go on as for every job. The [setup sheet](g-code.md) has a box of its own for a circuit board.

!!! danger "A narrow gap is a short circuit"
    A gap narrower than the cut is not cut, so its two nets stay joined. It is named with its width and place, and the job cannot be posted until it is solved.

## What the files have to look like

| Layer | What counts |
|---|---|
| Copper | Filled shapes, closed outlines and lines with a width of 0.1 mm or more. Holes in a shape are free of copper; an island in such a hole is copper again. Shapes that touch are one net |
| Holes | Circles, or round outlines (the radius may differ by 0.02 mm) |
| Outline | One closed line around the board; closed lines inside it are cut-outs |

- **Units:** a file that names its unit is read in it. For one that does not, the panel asks: millimetres, inches or pixels.
- **All files share one origin**, as the program that drew the board writes them.
- **The bottom** is taken as seen from above, through the board, as most programs draw it. **The bottom is drawn as seen from below** turns it over. Writing that reads the right way round in the file is the sign for that.
- **Which way round a bottom is** is judged by the holes that hit copper. When they fit both ways, or there are none, a note says that HackCAD cannot tell. When no hole hits the copper of a side, a note says so and asks whether all files belong to the same board.
- An outline that is open or crosses itself is refused, with the layer and the place. So is copper that reaches more than 0.1 mm over the edge.
- **A hole without copper on either side** is named with its place. That is right for a screw; for the leg of a part, copper is missing in the files.
- **Holes are not plated.** A board with two sides of copper says so: solder a wire or the leg of the part on both sides.
- A closed DXF outline inside another one is read as free of copper, and a note says so.

### What is not read

Copper that is left out would be cut away, and copper that is invented would join two nets. So nothing is left out in silence: it is named with its kind, its count and the place of the first.

| In the file | In a copper layer | In the holes and the outline |
|---|---|---|
| DXF `SOLID` and `TRACE`; SVG dots (lines without length with a round or square cap) | Copper | A dot is named, a solid is a closed line |
| DXF `HATCH`, `REGION`, meshes, shapes that are not flat, missing blocks and other kinds | Refused | Named |
| DXF points, dimensions and leaders | Named | Named |
| SVG clip paths, masks, filters, patterns, markers, dashed lines, pictures, copies from other files | Refused | Named |
| DXF lines that are not equally wide along their way | Refused | – |
| SVG style rules with more than one name, class or ID, such as `g path`; damaged style sheets | Refused, with the selector | Named |
| SVG colours that HackCAD does not know, such as `var(--gap)` | Refused | Named |
| An SVG path that ends at a mistake | Refused | Named |
| White over copper, however the file writes white | Refused with its place, except a drill mark inside a pad | – |
| More than one colour in an SVG file | All are copper, and a note names the colours. A gap painted in a dark colour would fill the space between two nets: cut it out of the copper | – |
| Shapes that can be seen through | Copper, with a note. Fully transparent ones are not there | – |

Reading is shared with [drawings on a face](decoration.md). There the same list stands under the width, and nothing is refused.

## What the job does

| Board | Setup A | Setup B |
|---|---|---|
| Copper on the top | Isolation, holes from the smallest size up, outline with tabs | – |
| Copper on the bottom | The same, with the blank turned over from the start | – |
| Copper on both sides | Holes of the registration pins, isolation of the top | Turned [on the X axis](two-sided-jobs.md): isolation of the bottom, holes, outline with tabs |

The outline comes last, so the board is held until then. Four tabs, 2 mm wide and 0.5 mm high, hold it in the blank. The drill goes 0.5 mm into the spoilboard.

### Isolation

- The cut is `tip + 2 × depth × tan(angle / 2)` wide. The [design check of a board](circuit-boards.md) uses the same calculation.
- The first pass has its edge on the copper. Each further pass goes outwards by the width less the overlap. Three passes with 50 % overlap clear twice the width of one cut.
- A gap that is at most 0.005 mm narrower than the cut is cut all the same. Each side loses less than that.
- With an overlap under 50 %, thin threads of copper can stay between passes.
- The depth goes from the thickness of the copper to 0.5 mm; 0.1 mm is the default. All passes run at that depth.
- For narrow gaps HackCAD offers the widest bit of the space or the member that gets in, else a smaller depth that is still 0.03 mm deeper than the copper. When neither fits, it offers nothing.

### Holes and outline

- A hole takes a drill within 0.05 mm of its size. Without one, the operation needs a bit and names the nearest that is there.
- A hole whose drill would take copper of a trace that does not belong to it is named, and there is no G-code until it is solved.
- The outline takes a bit of at most 2 mm. Copper nearer than 0.2 mm to the outline is named with its place; that is a warning and does not stop the G-code.

## What keeps the copper safe

1. The ways around the copper are worked out exactly from lines and arcs, not on a grid. A way keeps its distance to **all** copper, so it cannot take from a neighbour while it goes around a net.
2. A gap that no way goes through is found by a calculation of its own, from the distance between nets.
3. The [simulation](toolpath-simulation.md) checks the finished moves again. A move that takes more than 0.02 mm off the edge of a trace is a finding, and like every finding of the simulation it stops the [G-code](g-code.md).

All three compare with the copper **that was read**. None of them knows whether that is what the member drew.

When Z is zeroed on the table and not on the copper, the isolation warns: the thickness of this blank has to be measured. A blank that is 0.1 mm thinner than entered is not cut at all, and one that is
0.1 mm thicker is cut twice as deep.

```mermaid
flowchart TD
  files["SVG and DXF files"] --> read["board_layers<br/><small>units, sides, what is wrong</small>"]
  read --> board["MilledBoard<br/><small>a step of the project</small>"]
  board --> source["board_copper<br/><small>the board that a body is</small>"]
  source --> side["copper_side<br/><small>as the bit sees it in a setup</small>"]
  side --> isolate["isolate<br/><small>passes and narrow gaps</small>"]
  isolate --> paths["Toolpaths, simulation, G-code"]
  side --> check["copper_check<br/><small>the moves against the copper</small>"] --> paths
```

| File | What it does |
|---|---|
| `src/core/cam/board_layers.h` | Reads the files into a board, or says what is wrong and where |
| `src/core/cam/milled_board.h` | The board as a step of the project, and the side that a setup sees |
| `src/core/cam/copper.h`, `crossings.h` | Nets, narrow gaps and the ways around copper; `src/core/groups.h` joins what touches, for the assembly solver as well |
| `src/core/cam/isolate.h` | The isolation: width, passes, what is refused |
| `src/core/cam/board_job.h` | The setups, operations and bits of a new job, and the finer bit or depth on offer |
| `src/core/cam/copper_check.h` | The check in the simulation |
| `src/core/cam/board_views.cpp` | The views `board_import` and `board_milling` |
| `src/shell/board_import_panel.h`, `isolation_panel.h`, `gap_layer.h`, `board_work.h` | The two panels, the marks in the view, and what joins them |

### Where the next steps fit

- **A board drawn in HackCAD** (#125): `board_copper` answers which board a body is. It knows imported boards; one of the project is added there, and everything after it stays.
- **Height probing** (#101): every isolation move is a list of points at one depth. Nothing is built for it yet.

## Known limits

- **Never tried on a machine**, and no file of a real board program was compared; the tests write their own files.
- **No speeds for circuit boards.** No bit of the starter set has a published chip load for them. Type the feed of the maker, or enter the chip load in the [tool library](tool-library.md); without it there is no G-code.
- **A two-sided board needs a drill for the pins** as well.
- **Layers cannot be read again** into a board that is there. Undo and import once more, or make a new job.
- **Gerber and drill files** are not read. Export SVG or DXF.
- **Cut-outs inside the board** get no tabs and are cut before the holes are drilled (#441).
- **A hole that is drawn as a wide ring** is read at the middle of its line, so it can be too large (#442).
- **An SVG contour drawn with a line of 0.1 mm or more** is read as a trace along that line, without a note (#443). Look at the picture and at the number of pieces of copper.
- **Nets are pieces of copper.** Files have no names of nets, so a trace that is broken by mistake is not found.
- **A blank that is not flat** is not known. There is no height map yet (#101).

## Tests

| Test | What it checks |
|---|---|
| `copper_test.cpp` | Nets, gaps and distances against a calculation with points |
| `board_isolation_test.cpp` | On random copper on both sides, the moves are drawn on a raster of their own: no trace loses copper, and all nets are apart or their gap is named. Widths, offers, refusals, files in mm and inches |
| `board_drill_test.cpp` | The order, the holes of both sides on their pads, drills that are missing, a hole into a trace, tabs, copper near the edge, the finished G-code |
| `board_import_test.cpp` | Open and crossing outlines, units, mirroring, nested copper, kinds that are not read, white over copper, holes without copper, a bottom that fits both ways |
| `drawing_test.cpp` | The readers: every kind that is named, solids, dots, what is transparent |
| `viewport_board_milling_test.cpp` | Both panels, the list of gaps, the offer, two setups |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-31 | The page: import of layers, isolation, holes and outline (#100) |
| 2 | 2026-12-31 | After a review (#100): what is not read is named or refused, white over copper, holes without copper, the picture of a side, a zero beside the copper, dust and the meter |
| 3 | 2026-12-31 | After a second review (#100): white in every spelling, more than one colour, style rules, damaged paths, a side that no hole meets |
