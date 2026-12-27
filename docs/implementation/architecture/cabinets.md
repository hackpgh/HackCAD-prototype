---
title: Cabinets, drawers and panels from boards
---

# Cabinets, drawers and panels from boards

How a cabinet is made from its outside size, how it gets drawers, and how a wide panel is planned from boards, as the code on `main` is built (#77).
It implements R-WOOD-008 and R-WOOD-009 on the screen DLG-WOOD-01, and R-WOOD-010 on SCR-WOOD-05, but for the cut list. The steps are features of
M-FEAT-1 that A-EVAL-1 works out. The slides are library parts (A-LIB-1). The joints are those of [Joinery](joinery.md), and the sheets and boards come from [Lumber and sheet goods](stock.md).

## What a member can do

**A cabinet.** Set a sheet as the project stock, choose **Cabinet** and type width, depth and height, or formulas for them. The view shows the five
panels before anything is made. OK adds two sides, a top, a bottom and a back with their eight joints; one Undo takes them all away. A list in the
properties shows the panels whenever a part of the cabinet is selected. Pointing at a row lights up its panel, **Edit panel** gives it another sheet or
moves its front edge, and **Edit joint** opens the tool Joinery. **Edit size** changes the whole cabinet, and what was changed in a single panel stays.

**Drawers.** Choose **Drawers** and click the cabinet, or select it first. Say how many (1 to 12), even or graduated, with fronts over the edges or
inside the opening. A drawing of the opening names each gap for the choice under the pointer. The longest slides that fit are taken. Slides that are
too long are refused, and a button takes the longest that fits.

**A panel from boards.** Set lumber as the project stock, choose **Panel from boards** and type length, width and how wide a board may be. A
44 × 22 in top from boards of 5 1/2 in gets four. A joint can be dragged in the view, and the panel shows the ends of the boards with their rings.

## How the parts fit together

```mermaid
flowchart TD
  settings["settings of the tool<br/><small>cabinet_mode, drawers_mode, glue_up_mode</small>"] -->|"cabinet_preview, glue_up_preview, on another thread"| draft["the command, worked out on a draft<br/><small>cabinets::drafted()</small>"]
  draft --> ghost["ghost, reason, facts in the panel"]
  settings -->|"add_cabinet, add_drawers"| parts["a part for every panel<br/><small>steps cabinet, drawers, panel, slides</small>"]
  parts --> place["where each part lies<br/><small>core/features/cabinet.cpp</small>"]
  parts --> joints["ordinary steps joint between them<br/><small>core/joints</small>"]
  parts --> view["view cabinets<br/><small>cabinet_facts, the list</small>"]
  settings -->|"add_glue_up"| panel["one body, step glue_up<br/><small>core/eval/model_stock.cpp</small>"]
  panel --> boards["view glue_ups: every board"]
```

| File | What it does |
|---|---|
| `src/core/features/cabinet.h` | Where each part of a cabinet and of its drawers lies, as plain boxes; the fixed sizes; the refusals |
| `src/core/eval/model_cabinets.h` | The steps `cabinet`, `panel`, `drawers` and `slides` |
| `src/core/cabinets/cabinets.h` | The commands, the views `cabinets` and `cabinet_preview`, and the slides found in a library |
| `src/core/stock/glue_up.h` | `add_glue_up`, `edit_glue_up`, the views `glue_ups` and `glue_up_preview` |
| `src/shell/previewed_mode.h` | What the tools Joinery, Cabinet, Drawers and Panel from boards share: ask the core on every change, wait for the answer on Enter |
| `src/shell/cabinet_facts.h` | The list of panels in the properties, and the panel that lights up |
| `src/shell/cabinet_panel.h`, `drawers_panel.h`, `glue_up_panel.h` | The fields of the three tools; `stocked_panel.h` is what Cabinet and Panel from boards share to name their stock |
| `src/shell/drawer_section.h`, `board_ends.h` | The drawings of the opening and of the board ends |

## One part leads, the others follow

A cabinet is not one body. The first part, **Left side**, has the step `cabinet` with the three sizes. Every other part has a step `panel` that names it
in `of` and says what it is in `role`, such as `back`. A step works out its place from the settings and from the **real thickness** of all the parts, so a
panel that gets a thicker sheet moves the ones that meet it. Drawers are built the same way: the front of the first drawer has the step `drawers`.

The joints are added with the same function as those a member makes by hand, 1/4 in deep. This is why Edit joint can open Joinery, and why there is no
second kind of dado in the code. The top and the bottom of the 21 × 26 × 27 in cabinet from 0.71 in birch plywood become 20.08 in long that way.

What a member changed in one panel is kept on that panel, as `offset` or as its own stock, so a new size of the cabinet does not touch it.

When the cabinet becomes too small for its drawers, the drawers' step says why; the cabinet stays as it was asked for.

## The slides

`data/library/drawer-slide-side-mount.json` has eleven lengths, each with its gap, height and travel. The tool asks the library that is already in
memory, so a slow or missing shared folder does not hold up the window. The step keeps a copy of the slide's sizes, and the project opens without the
library. Another slide with the tag `drawer slide` in a space's library is offered too.

A pair of slides is one bought body with two bars of the real height. They show the room that slides need, not their shape.

## Boards that are only numbers

A panel from boards stays one body, so that every later tool works on it. The boards are worked out when somebody asks: the smallest number of equal
boards that are not wider than asked, plus the joints that were moved. A joint keeps 1 in on each side. The view `glue_ups` has, for every panel, its
length and thickness and each board with its width and the side of its rings. After a split each piece is divided again by its own size.

## Where the numbers come from

| Value | Source, checked on 2026-12-27 | Result |
|---|---|---|
| Slides: 8 to 28 in in steps of 2, 1/2 in on each side, 1.79 in high, travel about the length | Knape & Vogt, [catalogue OL3289](https://cdn.shopify.com/s/files/1/0692/2154/8145/files/OL3289.pdf), pages 3 and 9, and the [page of the 8400](https://knapeandvogt.com/products/8400-full-extension-box-or-file-drawer-slide) | Confirmed; the gap may be up to 0.03 in more, never less |
| Overlay 3/8 in | [Hinges for that overlay](https://www.barkerdoor.com/3-8-overlay-hinges-s/141.htm) | A standard article for doors |
| Inset gap 1/8 in | [Popular Woodworking, cabinet doors](https://www.popularwoodworking.com/techniques/how-to-install-a-cabinet-door/) | The upper limit for doors; nothing found for drawers |
| Groove of the bottom 1/4 × 1/4 in | [Popular Woodworking, drawers](https://www.popularwoodworking.com/techniques/four-good-ways-to-build-drawers/) | Confirmed |
| 1/8 in between fronts; box 1 in lower than its front; groove 1/2 in above the lower edge; 1/2 in behind the slides; graduated as 3 : 4 : 5; joints 1/4 in deep and the back 1/4 in from the rear edge; boards at least 1 in wide | None found | Assumed |
| Alternating rings keep the top flatter | Shop advice | Not checked against a study |

## Tests

`tests/core/cabinet_test.cpp` and `tests/core/glue_up_test.cpp` have a case for each test case of the requirements that the core can answer.
`tests/shell/viewport_cabinet_test.cpp` drives the three tools at 100 % and at 200 %. The screens are compared with their clauses by
`tests/shell/screens/`, in the states that `built.json` lists.

## Known limits

- **No cut list yet** (#81). It must take the boards of `glue_ups` in place of the one body.
- **Drawers take time.** The command `add_drawers` alone, without fetching the shapes or drawing, took 0.17 s for 3 drawers (26 bodies), 0.31 s for 6 (47 bodies) and
  0.63 s for 12 (89 bodies): two runs of a RelWithDebInfo build on a busy Apple computer, 2026-12-27. The time until the window shows
  them has no reliable figure: an early trial, whose conditions were not recorded, took about 1.6 s for 3 drawers and 3.3 s for 4.
- **Left side carries the cabinet.** If it is deleted, the other panels say that they have nothing to follow; Undo brings it back.
- **One kind of cabinet:** no shelves, doors, toe kick, face frame or divider, and one stack of drawers for each cabinet.
- **Screws are not modelled**, neither for the slides nor for the fronts.
- **The sheets of boxes and bottoms** are changed part by part afterwards.
- **Edit joint changes one joint**, not its twin on the other side.
- **Room on the sheet** is checked with joints of the standard depth.
- **The widths of boards cannot be typed** one by one, only dragged, so this needs a pointer. The model tree does not say how many boards a panel has.
- **Nothing moves a cabinet** after it is made; a second one is placed beside the first.
- **Reasons stay in English**, as with [Joinery](joinery.md#known-limits).
- **Not tried in the shop:** nobody has built a cabinet, a drawer or a table top from these sizes yet.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-27 | The page: cabinet, drawers and panels from boards (#77) |
| 2 | 2026-12-27 | The panels of the three tools (audit, #371) |
