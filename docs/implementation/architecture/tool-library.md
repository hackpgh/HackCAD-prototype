---
title: Tool library and speeds
---

# Tool library and speeds

How the bits of a CNC machine are kept, how one is chosen for a cut, and how the speeds of the cut are worked out, as the code is built (#91).
It implements R-CAM-005 to R-CAM-008 on the screens SCR-CAM-06 and SCR-CAM-02, keeps a bit as M-CAM-3, gives the recommendation and speeds of A-CAM-1 (P3) and extends the [machining jobs](machining-jobs.md).
The [toolpaths](toolpaths.md) use the bit, the depth of a pass and the speeds from here, and so does the [simulation](toolpath-simulation.md); [G-code](g-code.md) does the same.

!!! warning "Nobody has cut with these numbers"
    The chip loads, speeds and depths come from published data of the makers, the limits from the published data of the Shapeoko 3 XL. Neither was
    tried on the machine or compared with it. Start with Gentle on a piece of scrap. The panel says the same under the numbers.

## What a member can do

- The page **Tool library** in Settings, the command search and the panel **Plan a cut** open the library. It lists the bits by type and size.
  The bits of the space and the member's own come first, with shop name and drawer; bits of the starter set are marked as not owned.
- A bit can be added, changed and removed, in the library of the space or in the member's own. Sizes stay as they are typed, in inches or millimetres.
  Impossible sizes are refused at their field.
- **Plan a cut** under the job in the properties opens a panel. It asks for the kind of cut and what it needs, such as its depth and the narrowest place.
  Both are [read from the shape](toolpaths.md) of the model; the tools for the cuts in the toolbar open the same panel.
- One bit is **recommended**, with a sentence that says why. **Choose another** opens the library.
- **Gentle**, **Normal** and **Fast** show the spindle speed, feed, plunge, depth of a pass and number of passes. Each can be typed over. A number
  above the limit of the machine is refused, and one that the machine holds down is marked.
- **Fast lies above the published feed**, and the panel says so under the feed, with the published one beside it. A typed feed that is higher says it too.
- When the right bit is **missing**, the panel says so, offers the bits that can stand in with what each changes on the part, and marks the safe choice.
  Nothing is exchanged without a click. An operation without a bit is kept and shows "needs a bit".
- The job lists its bits as T1, T2 and so on. **Renumber tools** closes gaps in the order of use.

## How the parts fit together

```mermaid
flowchart TD
  data["data/bits/*.json<br/><small>the starter set</small>"] --> load["cam: bit_library<br/><small>src/core/cam/bit_library.cpp</small>"]
  space["bits/ of the space"] --> load
  mine["bits/ of the member"] --> load
  load <-->|"last copy"| cache["cache/space-bits.json<br/><small>in the member's folder</small>"]
  load -->|"hc_load_bits"| library["BitLibrary<br/><small>read on another thread</small>"]
  library -->|"bits as arguments"| choice["view bit_choice<br/><small>src/core/cam/choice_view.cpp</small>"]
  document["Document<br/><small>jobs, operations, material</small>"] --> choice
  rules["choice.cpp: which bit<br/>feeds.cpp: which numbers"] --> choice
  choice --> panel["CutPanel, RateField"]
  library --> dialog["ToolLibraryDialog, BitEditor"]
  dialog -->|"hc_change_bit_library"| space & mine
  panel -->|"add_operation, change_operation"| document
```

| File | What it does |
|---|---|
| `data/bits/*.json` | The starter set, each bit with the sources of its size and numbers |
| `src/core/cam/bit.h` | A bit, how its file is read and what makes it impossible |
| `src/core/cam/bit_library.h` | The three layers of bits, the last copy of the space's bits, saving and removing |
| `src/core/library/space_layer.h` | Reading and writing one kind of file in the space's folder and the member's; the stock library uses it too |
| `src/core/cam/material.h` | What a job is cut from, and which of the materials of the bits that is |
| `src/core/cam/feeds.h` | Speed, feed, plunge and depth, and the limits of the machine |
| `src/core/cam/choice.h`, `choice_view.cpp` | Which bit suits, which is best, which can stand in, and the view `bit_choice` |
| `src/core/hc_bits.cpp` | `hc_load_bits`, `hc_bits_text`, `hc_free_bits`, `hc_change_bit_library` |
| `src/shell/bit_library.h`, `tool_library_dialog.h`, `bit_editor.h` | The library in the window |
| `src/shell/library_shelf.h` | `LibraryShelf`, which `BitLibrary` and the stock library share: whose library, the folders, the two jobs beside the window and the signals `read` and `changed` (#405) |
| `src/shell/cut_panel.h`, `rate_field.h` | Plan a cut, and a field for a speed or a feed |
| `src/shell/bit_words.h`, `bit_icon.h` | The words and pictures of the bit types |

## The library

A bit is one JSON file. The starter set comes with HackCAD, a file in the folder `bits` of the [space](space-library.md) replaces it when it has the same ID,
and one in the member's own folder replaces both. A bit counts as **owned** when its file is in one of these two folders. When the space's folder cannot
be reached, the last copy is used and the library says so. A file with a mistake is left out and reported.

There is one list of bits. The [inlay](decoration.md) offers the widths of the flat bits of this library instead of a list of its own. The
[edge profiles](edge-profiles.md) and the router bases name no bits.

A job stores the whole bit in its list of tools, so that a project keeps its numbers when the library changes or is not there.

## How a bit is chosen

1. Bits are left out whose type does not suit the cut, which are wider than the narrowest place, or whose reach is shorter than the depth.
2. Only bits that the space or the member owns are recommended. The kind that suits best comes first: an upcut bit for a pocket, a compression or downcut bit for an outline in
   sheet goods, a 60° V-bit for lines up to 0.6 mm wide.
3. Among those the largest is taken, then one that the job uses already, then one with numbers for the material, then the lowest drawer name.

For a drill the size of the hole counts first. One of another size is named with the difference and has to be [accepted](hole-and-line-toolpaths.md#holes). A V-bit can have the width of its
tip and a tap has its pitch; a V-bit without a tip width counts as sharp.

If no owned bit suits, the operation needs a bit. Offered as a substitute is only a bit that takes away nothing that must stay. The one with the smallest
effect on the part comes first and is the safe choice.

## How the numbers are worked out

| Number | Rule |
|---|---|
| Spindle speed | The speed of the bit for the material, else 17,000 rpm, which is the lowest speed in the Shapeoko 3 chart. Then held within the range of the spindle |
| Feed | Spindle speed × cutting edges × chip load, times 0.7 for Gentle, 1 for Normal and 1.25 for Fast. Then held to the highest feed of the machine |
| Plunge | 30 % of the feed, held to the highest feed in Z |
| Depth of a pass | The published depth, times 0.7 for Gentle. Fast moves faster, never deeper |
| Drill | Goes straight down with the feed, in steps of three times its width. A typed plunge wins |
| Tap | Feed and plunge are the pitch times the spindle speed, so that the thread is not torn. No bit has a published speed for tapping, so it is asked for |

Example: the 1/4 in upcut #201 in plywood has 3 edges, 0.00176 in of chip load and 18,950 rpm. That is 100 in/min (2541 mm/min) at Normal and 70 in/min at Gentle.

Fast takes off 25 % more with each edge than the published chip load. `numbers()` therefore also gives the feed of that chip load at the same spindle speed
(`plain_feed`) and by how many percent the feed lies above it (`over`). When the limit of the machine holds the feed at or below it, nothing is said. The panel calls the
feed published only when the bit names a source and nobody has typed another number for the material since. The bits keep only the low end of a published
range, so the panel never says that Fast is still within one.

The factors 0.7, 1.25 and 30 % are our own choice, not published. A bit without a chip load for the material gets **no feed**, and one without a published
depth gets **no depth**: the panel asks for it.

A [circuit board](circuit-boards.md) is a material of its own, whatever the stock of the project is: its numbers are not those of plywood. No bit of the starter set
has numbers for it, so the panel asks for the chip load. A bought part has no material until a member chooses one.

A hole for a drill, and a drill in the library, is called as the Hole tool calls it: `#7 (0.201 in)`, `F (0.257 in)` or `4.2 mm`. The names come from the same table,
`data/holes/screw-holes.json`; see [holes](holes.md).

## Where the numbers come from

All were read on 2026-12-28. Every bit file names its sources with link and date.

| Source | Used for |
|---|---|
| [Carbide 3D, Shapeoko 3 Feeds & Speeds](https://web.archive.org/web/20200922022604/https://docs.carbide3d.com/support/supportfiles/S3_feeds_250.pdf), archived 2020 | Chip load, speed and depth of 1/4 in bits, and the speed of the smaller ones |
| [Carbide 3D, Nomad 883 chart](https://web.archive.org/web/20200922013444/https://docs.carbide3d.com/support/supportfiles/Nomad883_feeds_125.pdf), archived 2020 | Depth of 1/8 in bits, and their chip load in metal. The Nomad is a smaller machine |
| [LMT Onsrud, cutting data recommendations](https://onsrud.com/forms/cutting-data-recommendations.asp) | Chip load of the bits below 1/4 in, the lowest of each range. Made for industrial machines |
| [Whiteside, tool files for Fusion 360](https://www.whitesiderouterbits.com/pages/fusion-360-tool-files) of 2019 | Sizes of the Whiteside bits, compared with the catalogue of 2027, and the chip load of V-bits |
| Product pages of [Carbide 3D](https://shop.carbide3d.com/) and its [tool file](https://carbide3d.com/files/fusion360/Carbide3D.json) | Sizes of the Carbide 3D bits, and the numbers of the McFly |

Where sources differ or give a range, the lowest value is used. No depth is more than one diameter, even where the chart goes deeper. The Shapeoko 3 chart is for
the Carbide 3D #201 and #202; the other 1/4 in bits use it because nothing nearer was found. The site of Amana did not let itself be read, so nothing comes from there.

## The starter set

Eighteen bits to pick from. **It is not an inventory.** Nobody has listed yet what is in the drawers of the space, so none of these counts as owned until a member
saves it to the library.

| Kind | Bits |
|---|---|
| Flat, upcut | Carbide 3D #201 (1/4 in), #102 (1/8 in), #112 (1/16 in), #278Z and #274Z (one edge, 1/4 and 1/8 in, for plastic and soft metal); Whiteside RU2100 (1/4 in), RU1600 (1/8 in) |
| Flat, downcut | Whiteside RD2075 (1/4 in), RD1600 (1/8 in) |
| Flat, compression | Whiteside UD2102 (1/4 in) |
| Ball | Carbide 3D #202 (1/4 in), #101 (1/8 in), #111 (1/16 in) |
| V-bit | Carbide 3D #301 (90°), #302 (60°); Whiteside 1541 (60°) |
| Tapered ball | Whiteside SC64 |
| Surfacing | Carbide 3D McFly (1 in, wood only) |

## Known limits

- **Not tried.** See the warning at the top. A person who knows the machine has to look at the numbers before the first cut.
- **No published depth** was found for the 1/16 in bits, the V-bits and the SC64. The member has to type one.
- **No reach** is published for the Carbide 3D bits. Their cutting length counts as reach, which is the careful side.
- **No steel**, and no numbers for hardboard or circuit boards. The app asks for the chip load.
- **No drills, taps, countersinks** or bits with a 1/2 in shank are in the starter set. They can be added by hand.
- **The need of a cut is typed** for everything but pockets and contours of the model.
- **A bit that is not owned** has to be saved to a library before the panel takes it.
- **Unsaved changes** of a bit are lost when another bit is chosen in the list.
- Sizes are shown as precisely as the project shows lengths; the file keeps what was typed.

## Tests

| Test | What it covers |
|---|---|
| `tests/core/cam/bit_test.cpp` | Reading, refusing and saving bits, the three layers, the last copy, and that every number of the starter set has a source |
| `tests/core/cam/feeds_test.cpp` | Worked numbers, limits, missing values, how far a feed lies above the published one |
| `tests/core/cam/choice_test.cpp` | The recommended bit, substitutes, renumbering, the names of drills, a circuit board as the part |
| `shell.viewport_cut_test` | The panel and the library in the window |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-28 | The page: bits, recommendation, speeds and substitutes (#91) |
| 2 | 2026-12-28 | Circuit boards as a material, drills by their names (#91) |
| 3 | 2026-12-30 | The elements of the architecture that the page realizes (audit, #402) |
| 4 | 2026-12-30 | Depth and narrowest place of pockets and contours come from the model (#92) |
| 5 | 2026-12-30 | Drills of another size, the tip of a V-bit, the pitch of a tap; sizes of every cut come from the model (#93) |
