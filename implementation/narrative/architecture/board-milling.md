---
title: Milling a circuit board
---

# Milling a circuit board

How HackCAD turns the copper, holes and outline of a circuit board into a [machining job](machining-jobs.md), as the code is built (#100, #125). It implements R-CAM-035,
R-CAM-036, R-CAM-038 and R-ELEC-016 on the screens DLG-CAM-07, SCR-CAM-05 and SCR-ELEC-02. A board comes from files, or straight from a [board drawn in HackCAD](circuit-boards.md). A board is an ordinary job: its paths, [simulation](toolpath-simulation.md) and [G-code](g-code.md) are the ones of every
other job.

!!! warning "Nobody has milled a board with it"
    The paths are checked by calculation on random copper. No machine has cut one. Try the first board on a scrap of copper-clad material, with the whole blank lying flat: 0.05 mm of height
    already changes the width of the cut. A [height map](height-map.md) evens that out. Test with a meter that no nets touch before you put power on a board.

!!! danger "The dust of circuit board is harmful"
    Milling it makes fine glass dust. Use dust extraction and a fitting dust mask, and do not blow or sweep the dust off. The import, the isolation and the setup sheet say so too. The words
    are general, because no source with limits was at hand.

## A board drawn in HackCAD

1. **Mill this board** in the panel of the board makes the whole job with one click and opens the CAM tab on it: blank, zero, setups, isolation, holes and outline.
   One machine that is marked for circuit boards in its [setup](machine-setup.md) is taken. When none or several are marked, HackCAD asks for the machine.
2. Errors of the design check are listed, and no job is made. Connections that are still open only ask for a confirmation.
3. The job is **linked**. After an edit of the board it is out of date: the board and the CAM tab say so, and there is no G-code. **Update job** brings it up to the board. Undoing the edit does so too.
4. **Update job keeps** bits, feeds, passes, tabs and the pins while they still fit. An operation that was deleted comes back; switch it off when you do not want it. An operation that has nothing left to cut goes.
5. **Update job changes by itself** what would be wrong for the new board, and lists it in the job and in the notes before the files:
    - **Pins.** A pin that now stands in or too near the board or its copper, or in the way of the outline bit, gets a new place, as do the others. Do not use pin holes that were drilled before: start with a new blank, or drill the new holes first. When the blank has no good place for them, the update is refused with the reason.
    - **Depths.** A typed depth that went through the board before goes through it again. A cut that was blind and now goes through is named.
    - **Tabs** as high as a thinner board become lower.
6. When copper comes to a side that had none, or leaves one, other setups are needed. HackCAD asks before it makes the job anew.
7. **Gaps that are too narrow** for the bit of the job are marked on the board too, at the same places, with both widths. They are worked out from the board as it is now, so moving a trace shows at once whether it helped. **Choose a finer bit** goes to the isolation.
8. What the job does not make is listed with its place, for example a part without a known footprint, or a hole whose operation is switched off. That list does not stop the G-code: read it.
9. **A deleted board** leaves its job to look at, without G-code. **Choose another board** links the job to another one.

| Counts as a change of the board | Does not count |
|---|---|
| Copper and its nets, pads, vias, holes, outline, cut-outs, thickness, rules, bit and depth | Names, labels, silkscreen, the bodies of parts |

The bottom is kept as seen from above, and is turned over only in the setup that mills it. Filled copper areas and copper text do not exist on a board of HackCAD.

## A board from files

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
| Copper | Filled shapes, closed outlines and lines with a width of 0.1 mm or more. See below for files of closed lines alone. Holes in a shape are free of copper; an island in such a hole is copper again. Shapes that touch are one net |
| Holes | Circles, or round outlines (the radius may differ by 0.02 mm). See below for circles with a wide line |
| Outline | One closed line around the board; closed lines inside it are cut-outs |

- **Units:** a file that names its unit is read in it. For one that does not, the panel asks: millimetres, inches or pixels.
- **All files share one origin**, as the program that drew the board writes them.
- **The bottom** is taken as seen from above, through the board, as most programs draw it. **The bottom is drawn as seen from below** turns it over. Writing that reads the right way round in the file is the sign for that.
- **Which way round a bottom is** is judged by the holes that hit copper. When they fit both ways, or there are none, a note says that HackCAD cannot tell. When no hole hits the copper of a side, a note says so and asks whether all files belong to the same board.
- An outline that is open or crosses itself is refused, with the layer and the place. So is copper that reaches more than 0.1 mm over the edge.
- **A hole without copper on either side** is named with its place. That is right for a screw; for the leg of a part, copper is missing in the files.
- **Holes are not plated.** A board with two sides of copper says so: solder a wire or the leg of the part on both sides.
- A closed DXF outline inside another one is read as free of copper, and a note says so.

### Holes drawn as rings

A program can draw a hole as a circle with a wide line. The hole may be as wide as the inside of the ring, the middle of its line or the outside. The file does not say which, and the drill depends on it.

| Width of the line | What happens |
|---|---|
| Up to 0.05 mm, or a filled circle without a line | The middle of the line is the edge of the hole. Nothing is said, as a drill may differ by as much |
| Over 0.05 and up to 0.1 mm | The same, and a note names the first ring with its place and its three sizes |
| Over 0.1 mm | **Size of the holes** appears below the file. There is no job until **Inside the line**, **Middle of the line** or **Outside the line** is chosen |

- The choice counts for all rings of the file. Holes with thin lines keep their size. The limits are values of our own.
- It is kept with the board in the project. A file of the same name in the same project is read the same way, and the list shows it; another choice replaces it. A file with another name is asked about again.
- A choice that leaves nothing of a hole is refused with its place.

### Copper of closed lines

A file with nothing but closed lines can mean two things: traces as wide as the line, or the edges of copper that is not filled. Read the wrong way, a copper area is milled away but for a thin ring.

| What the copper file has | What happens |
|---|---|
| A filled shape, or a line that ends | Lines of 0.1 mm or more are traces. Nothing is asked |
| Only closed lines under 0.1 mm | They are the edges of copper, and a note says so |
| Only closed lines of one width, from 0.1 up to 0.5 mm | **Lines of the top** or **Lines of the bottom** appears below the file. There is no job until **Traces** or **Edges of copper** is chosen |
| Only closed lines, some wider than 0.5 mm or of several widths | Traces, and a note says so. The list is there for a change |
| Only rings around holes, with copper up to the hole | They are pads. Nothing is asked |

- As edges, the copper reaches to the middle of the line.
- The choice is kept as the one for holes is. The limits are values of our own.

### What is not read

Copper that is left out would be cut away, and copper that is invented would join two nets. So nothing is left out in silence: it is named with its kind, its count and the place of the first.

| In the file | In a copper layer | In the holes and the outline |
|---|---|---|
| DXF `SOLID` and `TRACE`; SVG dots (lines without length with a round or square cap) | Copper | A dot is named, a solid is a closed line |
| DXF `HATCH`, `REGION`, meshes, shapes that are not flat, missing blocks and other kinds | Refused | Named |
| DXF points, dimensions and leaders | Named | Named |
| SVG clip paths, masks, filters, patterns, markers, dashed lines, pictures, copies from other files | Refused | Named |
| DXF lines that are not equally wide along their way | Refused | – |
| Lines of 0.1 mm or more that a scale stretches one way more than the other | Refused with their place | Refused when a hole depends on the width |
| SVG lines that keep their width on the screen (`non-scaling-stroke`) under a scale | Refused with their place | Refused when a hole depends on the width |
| DXF things on a layer that is off or frozen, hidden by themselves or on a paper layout | Not there, and named with the place of the first | The same |
| A style sheet in another file (`xml-stylesheet`) | Refused | Named |
| Texts | Left out, and counted in a note | The same |
| SVG style rules with more than one name, class or ID, such as `g path`; damaged style sheets | Refused, with the selector | Named |
| SVG colours that HackCAD does not know, such as `var(--gap)` | Refused | Named |
| An SVG path that ends at a mistake | Refused | Named |
| White over copper, however the file writes white | Refused with its place, except a drill mark inside a pad | – |
| More than one colour in a file; in DXF the colour of the thing, its layer or its block | All are copper, and a note names the colours. A gap painted in a dark colour would fill the space between two nets: cut it out of the copper | – |
| Shapes that can be seen through | Copper, with a note. Fully transparent ones are not there | – |

Reading is shared with [drawings on a face](decoration.md). There the same list stands under the width, and nothing is refused.

## What the job does

| Board | Setup A | Setup B |
|---|---|---|
| Copper on the top | Isolation, holes from the smallest size up, outline with tabs | – |
| Copper on the bottom | The same, with the blank turned over from the start | – |
| Copper on both sides | Holes of the registration pins, isolation of the top | Turned [on the X axis](two-sided-jobs.md): isolation of the bottom, holes, outline with tabs |

The outline comes last, so the board is held until then. Openings inside the board are cut after the holes and just before the outline, with tabs as well. Four tabs, 2 mm wide and 0.5 mm high, hold it in the blank. A small opening gets as many as find room; a piece that is left without tabs is named with its place. The drill goes 0.5 mm into the spoilboard.

### Isolation

- The cut is `tip + 2 × depth × tan(angle / 2)` wide. The [design check of a board](circuit-boards.md) uses the same calculation.
- The first pass has its edge on the copper. Each further pass goes outwards by the width less the overlap. Three passes with 50 % overlap clear twice the width of one cut.
- A gap that is at most 0.005 mm narrower than the cut is cut all the same. Each side loses less than that.
- With an overlap under 50 %, thin threads of copper can stay between passes.
- The depth goes from the thickness of the copper to 0.5 mm; 0.1 mm is the default. With a [height map](height-map.md) it is at least 0.01 mm more than the copper. All passes run at that depth.
- For narrow gaps HackCAD offers the widest bit of the space or the member that gets in, else a smaller depth that is still 0.03 mm deeper than the copper. When neither fits, it offers nothing.

### Holes and outline

- A hole takes a drill within 0.05 mm of its size. Without one, the operation needs a bit and names the nearest that is there.
- A hole whose drill would take copper of a trace that does not belong to it is named, and there is no G-code until it is solved.
- The outline takes a bit of at most 2 mm. Copper nearer than 0.2 mm to the outline is named with its place; that is a warning and does not stop the G-code.
- A hole, an opening or an outline that does not go through the board is named before the files are written. It is not refused, as it may be wanted.
- A hole of a registration pin in the board or its copper stops the G-code. In the waste of an opening it is allowed, and so is a pin that is typed into an ordinary part.
- When the body of the board was changed in Model, nobody knows where the copper lies. Then holes, openings and the outline are held back too, also with the isolation switched off.

## What keeps the copper safe

1. The ways around the copper are worked out exactly from lines and arcs, not on a grid. A way keeps its distance to **all** copper, so it cannot take from a neighbour while it goes around a net.
2. A gap that no way goes through is found by a calculation of its own, from the distance between nets.
3. The [simulation](toolpath-simulation.md) checks the finished moves again. A move that takes more than 0.02 mm off the edge of a trace is a finding, and like every finding of the simulation it stops the [G-code](g-code.md).

All three compare with the copper **that was read**. None of them knows whether that is what the member drew.

When Z is zeroed on the table and not on the copper, the isolation warns: the thickness of this blank has to be measured. A blank that is 0.1 mm thinner than entered is not cut at all, and one that is
0.1 mm thicker is cut twice as deep.

```mermaid
flowchart TD
  drawn["Board of the project<br/><small>project_board, worked out from the model as it is</small>"] --> source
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
| `src/core/cam/project_board.h` | A board of the project as machining sees it, its revision mark, how a job stands to it, and what is left out |
| `src/core/cam/board_update.h` | The commands `mill_board` and `update_board_job` |
| `src/core/cam/project_board_view.cpp` | The view behind the box on the board: state, problem, gaps, what is left out |
| `src/core/cam/copper.h`, `crossings.h` | Nets, narrow gaps and the ways around copper; `src/core/groups.h` joins what touches, for the assembly solver as well |
| `src/core/cam/isolate.h` | The isolation: width, passes, what is refused |
| `src/core/cam/board_job.h` | The setups, operations and bits of a new job, and the finer bit or depth on offer |
| `src/core/cam/copper_check.h` | The check in the simulation |
| `src/core/cam/board_views.cpp` | The views `board_import` and `board_milling` |
| `src/shell/board_import_panel.h`, `isolation_panel.h`, `gap_layer.h`, `board_work.h` | The two panels, the marks in the view, and what joins them |
| `src/shell/board_mill_box.h`, `board_source.h`, `mill_work.h` | The box Mill this board, the line of the source in the isolation, and the work behind both in the background |

`board_copper` answers which board a body is, imported or of the project; everything after it is the same for both. The job stores the revision mark of the board that it was made for. Paths are always worked out
from the model as it is now, and posting compares the marks, so old G-code is not written for a changed board.

### Where the next steps fit

- **Uneven blanks** (#101): the isolation follows a [height map](height-map.md) that a member measures.

## Known limits

- **A board [linked from KiCad](kicad-link.md) is not milled** as a board of the project. Export its copper, holes and outline as SVG or DXF and import them.
- **Never tried on a machine**, and no file of a real board program was compared; the tests write their own files.
- **No speeds for circuit boards.** No bit of the starter set has a published chip load for them. Type the feed of the maker, or enter the chip load in the [tool library](tool-library.md); without it there is no G-code.
- **A two-sided board needs a drill for the pins** as well.
- **Layers cannot be read again** into a board that is there. Undo and import once more, or make a new job.
- **Gerber and drill files** are not read. Export SVG or DXF.
- **A wire is not milled.** The job has the two holes and the pads of each [jumper](promote-and-jumpers.md); the wire is soldered in by hand.
- **On a large board** one click or Update job can hold the window for about 0.3 s. The search for gaps runs in the background.
- **A job saved before 2027-01-01** does not know for which thickness its depths were typed. Update job leaves them; a cut that does not go through is named before the files.
- **Each machine has to be marked** for circuit boards once, in its setup. None is marked at first, and a copy of a machine does not take the mark over.
- **Rings of both kinds in one file**, some meant inside the line and some outside, cannot be told apart: one choice counts for the file. Split the file, or correct the sizes where it was drawn.
- **Contours beside filled shapes or open lines** are read as traces when their line is 0.1 mm wide or more, without a question. Look at the picture and at the number of pieces of copper.
- **Line weights of a DXF file** are not read: a line without a width in the file is the edge of copper. Entities of a hidden block are not listed one by one; the block is named.
- **Nets are pieces of copper.** Files have no names of nets, so a trace that is broken by mistake is not found.
- **A blank that is not flat** is known only when a member measures a [height map](height-map.md) of each side.

## Tests

| Test | What it checks |
|---|---|
| `copper_test.cpp` | Nets, gaps and distances against a calculation with points |
| `board_isolation_test.cpp` | On random copper on both sides, the moves are drawn on a raster of their own: no trace loses copper, and all nets are apart or their gap is named. Widths, offers, refusals, files in mm and inches |
| `board_drill_test.cpp` | The order, the holes of both sides on their pads, drills that are missing, a hole into a trace, tabs, copper near the edge, the finished G-code |
| `board_import_test.cpp` | Open and crossing outlines, units, mirroring, nested copper, kinds that are not read, white over copper, holes without copper, a bottom that fits both ways, holes drawn as rings, copper of closed lines |
| `project_board_test.cpp` | Boards of the project: copper of every kind, both sides and holes at places worked out by hand, the revision mark, Update job, a deleted board, gaps, what is left out, openings |
| `viewport_mill_board_test.cpp` | The same in the window, with the mouse |
| `drawing_test.cpp` | The readers: every kind that is named, solids, dots, what is transparent |
| `project_board_update_test.cpp` | Boards that change size, place or thickness: pins, depths, tabs, small openings, and what is refused or named |
| `viewport_board_milling_test.cpp` | Both panels, the choices for rings and for closed lines and that they are kept, the list of gaps, the offer, two setups |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-31 | The page: import of layers, isolation, holes and outline (#100) |
| 2 | 2026-12-31 | After a review (#100): what is not read is named or refused, white over copper, holes without copper, the picture of a side, a zero beside the copper, dust and the meter |
| 3 | 2026-12-31 | After a second review (#100): white in every spelling, more than one colour, style rules, damaged paths, a side that no hole meets |
| 4 | 2026-12-31 | A board drawn in HackCAD is milled with one click and stays linked to its job; openings have tabs and come after the holes (#125) |
| 5 | 2027-01-01 | After a review (#125): an update makes pins, depths and tabs right for the new board and lists what it changed; small openings; cuts that do not go through |
| 6 | 2027-01-01 | Holes and pads of jumpers (#129) |
| 7 | 2027-01-01 | The isolation can follow a height map (#101) |
| 8 | 2027-01-02 | Holes drawn as wide rings: the member chooses the edge, and the board keeps it (#442) |
| 9 | 2027-01-02 | Copper of closed lines alone: the member chooses traces or edges (#443) |
| 10 | 2027-01-02 | Hidden things, stretched lines, lines as wide as the screen says, style sheets in other files, colours of DXF files and texts of holes and outline are said (#445) |
