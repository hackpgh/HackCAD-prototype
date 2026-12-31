---
title: Toolpaths for holes, lines and the top
---

# Toolpaths for holes, lines and the top

How HackCAD drills, bores, taps and countersinks holes, engraves and carves lines, and takes the top of a blank off, as the code is built (#93).
It implements R-CAM-013 to R-CAM-016 on the screens SCR-CAM-01, SCR-CAM-02 and SCR-CAM-06. It uses the offsets, the store of paths and the drawing of the
[toolpaths for pockets and contours](toolpaths.md), and bit and speeds of the [tool library](tool-library.md).

!!! warning "Nobody has cut along these paths"
    The paths are checked by calculation, against known shapes and against random ones. No machine has run one, and HackCAD cannot write G-code yet.

## What a member can do

- The toolbar has a tool for each cut: **Face**, **Spot**, **Drill**, **Bore**, **Tap**, **Countersink**, **Engrave** and **V-carve**, beside **Pocket** and **Contour**.
  Its tip and the line in the panel say in plain words what the cut does.
- **Cuts from the model** already lists the holes, countersinks and engravings of a part. Each gets its path once it has a bit.
- Depths, widths and angles come from the model. A typed value wins.
  Every depth [counts from the top of the blank](toolpaths.md#from-where-a-depth-counts).
- A **drill of another size** than the hole is named with the difference. It has no path until **Use this drill all the same** is ticked.
- What cannot be made safely has no path, and the panel says why. What comes out a little different from the drawing has a path and an amber line.

| Cut | What the bit does |
|---|---|
| Face | Rows over the whole top, down to the top of the part, from beside the blank |
| Spot | A small cone that a drill starts in, half as wide as the hole and never below its floor |
| Drill | Straight down. A hole deeper than three times its width is drilled in steps, and the drill comes out after each |
| Bore | A flat bit goes round and round, then once more at full depth for the last 0.1 mm of the wall |
| Tap | Down and up at the same feed, which is the pitch of the thread times the spindle speed |
| Countersink | A cone as wide as the screw head |
| Engrave | Along the middle of a line, as deep as makes it as wide as drawn |
| V-carve | Between the edges of a shape, deeper where it is wider, so that the bit touches both edges |

## What keeps a path safe

A path that breaks one of these rules is not given out. The operation shows a problem instead.

- **Straight down only with a bit that can.** Drills and taps go straight down. Every other bit goes down on a ramp or round and round, unless it is marked as one that
  cuts straight down. No bit of the starter set is marked so.
- **Never deeper than the bit cuts**, measured from the top of the blank.
- **Never below the blank by more than was allowed.** A hole through the part ends 0.5 mm below the blank, or as far as is typed at **Below the blank**. The panel
  then asks for a board under the work.
- **No fast move through material.** Fast moves sideways are above the blank. In a hole a drill goes back down fast only to above the floor that it has already cut.
- **A carved line is never wider or deeper than the drawing asks.** In a V-carve a spot narrower than the tip stays as it is and is marked. An engraving draws it 0.05 mm deep and says that it is wider than drawn.
- **A tap needs a hole.** Without a drill, bore or pocket operation before it at the same place it has no path, and also not without a spindle speed.

## How the parts fit together

```mermaid
flowchart TD
  operation["Operation<br/><small>faces, bit, settings</small>"] --> toolpath["toolpath<br/><small>which kind of work</small>"]
  piece["Workpiece<br/><small>the body as it lies in a setup</small>"] --> reader["HoleReader<br/><small>holes and cones</small>"]
  piece --> room["Room<br/><small>closed shapes and floors</small>"]
  toolpath --> holes["cut_holes"] & face["cut_face"] & lines["cut_lines"]
  reader --> holes
  room --> face & lines
  holes --> down["drill, tap, bore, sink"]
  face --> clear["clear"]
  lines --> carve["v_carve, engrave"]
  down & clear & carve --> store["PathStore"]
```

| File | What it does |
|---|---|
| `src/core/cam/hole_place.h` | Finds the round holes and cones in the chosen faces, and whether a bit gets down to them |
| `src/core/cam/hole_path.h`, `hole_work.cpp` | The ways of drill, tap, flat bit and countersink; and which depth, which warnings and which refusals |
| `src/core/cam/v_cut.h`, `line_work.cpp` | Carving and engraving; and how deep they may go |
| `src/core/cam/face_work.cpp` | Facing, with the ways of a pocket that is open all round |
| `src/core/cam/made.h` | Which step of the history made a face, for the thread, the fit and the head of a hole |
| `src/core/cam/work_parts.h` | What all kinds of work share |
| `src/shell/cam_bar.h`, `cut_shape.h`, `bit_words.h` | The tools, the rows of the panel and the words for each cut |

## Holes

- A hole through the part is drilled until the **tip** is below the blank. The cone of the tip then still stands in the lower edge of the hole. The panel says how far the drill has to go for a full width.
- A drill counts as the right one up to 0.05 mm of difference. Above that the member has to accept it. Another drill has to be accepted again.
- A hole with a **fit** is bored to the middle between its limits; see [fits](fits.md). For the drill before it, any width from half the hole to 0.5 mm less than the hole is taken.
- Several holes are cut from the left one on, always the nearest next, so the order does not depend on the order in which they were selected.
- On a machine that cannot tap, a threaded hole gets its mark and drill, and a note that the thread is cut by hand.

## Lines and carving

The bit follows the centres of the largest circles that fit between the edges. How wide a circle is gives how deep the bit goes. Where the shape is wider than the bit
can carve, the floor is flat, with ridges of 0.1 mm, at most 0.2 mm. The bit never goes deeper than its cutting length
or than 1 mm above the underside of the part, and in a V-carve also not below the floor in the model or a typed depth.

The shape has to begin at the top of the part with upright sides. An engraving may go deeper than the model has it, to be as wide as drawn, and the panel says so.

## Facing

Facing takes off what the blank has above the part. The number of **Passes** follows from the bit, or is typed. More per pass than the bit is meant for is allowed and named.
The bit goes down beside the blank and stays 0.5 mm off a wall beside the face. That strip stays and is named. Facing is not among the cuts from the model: a member adds it.
The setups after it [count on the thinner blank](toolpaths.md#what-the-setups-before-leave).

## Known limits

- **Never run on a machine.**
- **Clamps are unknown.** This matters most for facing, which runs over the whole top.
- **The starter set has no drill, countersink or tap**, and no speeds for taps. A member adds their own.
- **Tapping needs a machine whose feed is locked to the spindle.** Turning the spindle back for the way up belongs to G-code (#96).
- **Notes stand on the operation only**, not on the [setup sheet](two-sided-jobs.md).
- **A V-bit without a tip width counts as sharp.** The cut says so. A blunt tip makes the lines wider than drawn.
- **A mark or a countersink can end a little higher than its number.** A bit that is not marked as one that cuts straight down goes round and round and stays 0.05 mm beside the middle, so with a 90 degree
  bit the tip of the cone is 0.05 mm less deep. It is never deeper.

## Where the numbers come from

| Number | Source |
|---|---|
| Steps for holes deeper than about three diameters | [Wikipedia, Drilling](https://en.wikipedia.org/wiki/Drilling), checked 2026-12-30. It allows steps of up to five diameters; HackCAD takes three |
| Feed of a tap is pitch times spindle speed | [LinuxCNC, G33.1](https://linuxcnc.org/docs/html/gcode/g-code.html), checked 2026-12-30: the way for each turn of the spindle |
| 2 mm out of the hole after a step, 0.05 mm of difference of a drill, 0.1 mm for the last way round, 0.5 mm below the blank, 0.5 mm off a wall, 1 mm left under a carving, ridges of 0.1 mm | Our own choice. No published figure was found |

## Tests

| Test | What it checks |
|---|---|
| `hole_path_test.cpp`, `holes_test.cpp` | Known holes, and on 60 random sets of holes and 24 random parts: no fast move through material, nothing pushed straight down that cannot, no deeper than the bit cuts |
| `v_cut_test.cpp` | On 60 random shapes the cut stays inside the drawing, is not too deep and touches both edges |
| `facing_path_test.cpp`, `faces_and_lines_test.cpp` | On 40 random faces and 24 random parts the walls stay whole and the top is cleared |
| `hole_choice_test.cpp` | Which bit suits a hole, and the difference of a drill |
| `viewport_hole_cut_test.cpp` | The tools and their explanations, the panel, a drill of another size, the tip of a V-bit and the pitch of a tap |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The page: holes, countersinks, engraving, V-carve and facing (#93) |
| 2 | 2026-12-30 | Typed depths count from the top of the blank, as the shown ones do (#423) |
| 3 | 2026-12-30 | Facing makes the blank thinner for the setups after it (#425) |
| 4 | 2026-12-31 | Pin holes have a path, described with the [jobs that cut both sides](two-sided-jobs.md) (#94) |
