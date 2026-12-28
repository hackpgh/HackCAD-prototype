---
title: Metal stock
---

# Metal stock

How bars, plates, tubes and angles are picked from the library and become parts, as the code on `main` is built (#84). It implements
R-MACH-001 on the screen SCR-MACH-01. The library, its three layers and the copy in the project are those of
[Lumber and sheet goods](stock.md); this page has what is different for metal.

## What a member can do

- The shelf **Metal stock** of the Library rail has six shapes with a picture: Flat bar, Plate, Round, Square, Tube and Angle. Below are the
  sizes of the shape, the units of the project first, a search, and the **Alloy**. "1/4 x 2" finds a size, and "6061" those that are sold in it.
- A double-click on a size, or dragging it into the view, starts the tool **Metal bar**: the bar shows in the view and its length is ready to
  type, also as a formula such as `plate_l + 1/2 in`. A plate asks for a width too. Enter makes the part.
- **Use this stock** gives the metal to the selected part. A part that was made with Metal bar then takes the new section and keeps its length.
- **No such size · Add your own** opens a new stock in the properties, for the member or for the space, as for lumber.
- A formula reads `stock.thickness`, `stock.width` and, of a tube, `stock.wall`. The drawing names the metal and its alloy as the material.
- The tool stands in the toolbar of a Machining project. In the other project types it is found with the search or with "Show all tools",
  and the shelf under "All shelves".

## How the parts fit together

```mermaid
flowchart TD
  data["data/stock/6-metal-*.json, 7-metal-*.json<br/><small>inch and metric sizes with their alloys</small>"] --> load["stock::load_library()"]
  own["space and member folders"] --> load
  load -->|"hc_load_stock"| shelf["MetalShelf<br/><small>shape, size, alloy</small>"]
  shelf -->|"ID of the size in one alloy"| mode["MetalBarMode, MetalBarPanel<br/><small>length, width of a plate</small>"]
  mode -->|"add_stock_bar, edit_stock_bar"| step["step stock_bar<br/><small>src/core/stock/cut.cpp</small>"]
  step --> solid["the solid with its section"]
```

| File | What it does |
|---|---|
| `data/stock/6-metal-*-inch.json`, `7-metal-*-metric.json` | The built-in sizes, one file for each shape and unit system, with source and alloys |
| `src/core/stock/library.h` | The forms of metal, their sizes as text, the alloys (`alloys_of`, `in_alloy`), and why a section cannot be (`section_problem`) |
| `src/core/stock/cut.h` | The step `stock_bar` and its commands |
| `src/shell/metal_shelf.h` | The shelf: shapes, search, sizes, alloy |
| `src/shell/metal_bar_mode.h`, `metal_bar_panel.h` | The tool Metal bar and its fields |

A size is one entry with the list of its alloys. The project gets a copy in **one** alloy, called after both, such as
"Flat bar 1/4 × 2 in, Steel 1018", and does not follow the library later. A size of a space or a member that names no alloy can be chosen in
every alloy that the library knows.

The first bar lies with its lower corner at the origin, along the red axis. The next one lies to the right of what is there. The part is made on
the CNC machine (process `cnc`) in every project type.

## Metal among the wood

Metal has no grain, no board feet and no length that it is sold in. Its parts are not in the rows of the cut list, the lumber order or the sheet
layout; a line below the [cut list](cut-list.md) names them, as for other parts that are made another way. Cut from stock and Panel from boards
refuse a metal, and Metal bar refuses a board.

## Where the sizes come from

Every entry names its source with a link. All were read on 2026-12-28. The numbers are the sizes that the metal is sold by, and the part is made
exactly that big. How far real metal may be off is not in the library.

| Sizes | Source | Number |
|---|---|---|
| Inch: flat bar, plate, round, square, round and square tube, angle | [Speedy Metals](https://www.speedymetals.com), product pages by shape and alloy | 67, 13, 14, 14, 73, 41, 29: together 251 |
| Metric: the same | [Parker Steel, 2026 Metric Metals Reference Guide](https://www.metricmetal.com/wp-content/uploads/2026/05/MetricMetal_ReferenceGuide-With-TOC-Links2026_05182026.pdf) | 55, 11, 11, 10, 29, 26, 38: together 180 |

The alloys are the ones that the source sells the shape in. They are not always the four that people ask for first:

- **Steel.** Bars and the metric angle are 1018; plate and the inch angle are A-36. The inch round tube is "DOM" steel and the inch square tube steel without a grade: the
  dealer names none. Metric tubes of steel are E235.
- **Aluminium.** Plate, and in inch also bars, round tube and angle, are 6061-T6; inch square tube is 6063-T52. Metric bars, tubes and angles are 6060-T6.
- **Brass.** Inch bars and the metric round bar are 360. Inch plate is 260, metric plate and round tube are 272, metric flat bar is 378 and square bar 385. There is no
  brass angle, square tube or inch round tube.
- The metric guide names its alloys for a table and not for each size in it, so a size can be missing in one of them. The note of the stock says so.

## Known limits

- **Square corners.** Angles and square tubes are drawn without the rounding that real ones have. A part that sits in such a corner needs room.
- **No tolerances, weights or prices.** Hot rolled steel in particular is not exact: measure before a fit depends on it.
- **Walls are measures, not gauge numbers.** Someone who knows only "16 gauge" has to look up the wall.
- **Angles have two equal legs.** Unequal ones, channel, beams and hexagon bars are not in the library.
- **The first length** (6 in or 150 mm) and the first width of a plate (4 in or 100 mm) are our own choice.
- **Nothing was compared with a rack**, and nothing was cut from it yet.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-28 | The page: the shelf, the tool Metal bar and the sizes (#84) |
