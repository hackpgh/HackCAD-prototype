---
title: Toolpaths for pockets and contours
---

# Toolpaths for pockets and contours

How HackCAD finds the cuts of a part and works out where the bit goes for pockets and contours, as the code is built (#92).
It implements R-CAM-009 to R-CAM-012 on the screens SCR-CAM-01 and SCR-CAM-02 and is the toolpath part of A-CAM-1 (P1). It builds on the
[machining jobs](machining-jobs.md) and takes bit, depth per pass and speeds from the [tool library](tool-library.md).
[Holes, lines and facing](hole-and-line-toolpaths.md) have a page of their own. The [simulation](toolpath-simulation.md) cuts the blank along them on the screen. [Two-sided jobs](two-sided-jobs.md) turn the blank over between two setups. [G-code](g-code.md) is written from the same moves. Reliefs (#98, #99) come later.

!!! warning "Nobody has cut along these paths"
    The paths are checked by calculation against the shape of the part. No machine has run one yet.

## What a member can do

- **Create job** finds the pockets, openings and holes that the bit reaches from above and makes an operation for each of them.
  **Cuts from the model** does the same later for whatever has no cut yet. The panel of the job says how many shapes that is, and which can only be cut from the other side.
- The tools **Pocket** and **Contour** in the toolbar plan a cut for the faces that are selected in the view. The panel says how many shapes it cuts, how deep
  they are and how wide the narrowest place is. All of that is read from the model. The depth [counts from the top of the blank](#from-where-a-depth-counts), and a line under it says so.
- The bit is still the member's choice. The panel recommends one that fits the narrowest place.
- The path is drawn on the part: solid where the bit cuts, dotted where it moves above the blank. With an operation selected the others are faded.
- Where the bit does not get in, a cross stands in the view, and the panel says how wide the place is. **Use a smaller bit** picks one that fits.
- A contour that cuts a piece free leaves **tabs**. Their number, width and height are fields of the panel.
- The setup lists each operation with its state: ready with about how long it takes, needs a bit, or what is wrong.
- After a change of the model or of a cut the old paths go away at once, and the new ones appear when they are worked out. The window stays usable.

## How the parts fit together

```mermaid
flowchart TD
  body["Body of the part"] --> piece["Workpiece<br/><small>the body as it lies in a setup</small>"]
  piece --> proposals["proposals<br/><small>one operation for each step of the history</small>"]
  proposals -->|"add_job, add_model_operations"| document["Document<br/><small>operations, no paths</small>"]
  piece --> room["Room<br/><small>where the bit may be, by depth</small>"]
  document --> toolpath["toolpath"]
  numbers["bit, depth per pass and speeds<br/><small>tool library</small>"] --> toolpath
  room --> toolpath
  toolpath --> clear["clear<br/><small>pockets</small>"]
  toolpath --> follow["follow and lay_tabs<br/><small>contours</small>"]
  clear & follow --> space["Space<br/><small>offsets of lines and arcs</small>"]
  clear & follow --> store["PathStore<br/><small>paths by what they come from</small>"]
  store -->|"view toolpaths"| paths["CamPaths<br/><small>read beside the window</small>"]
  paths --> layer["ToolpathLayer"] & list["SetupTree, JobOverview, CutPanel"]
```

| File | What it does |
|---|---|
| `src/core/cam/workpiece.h` | Reads the body from above: the room over the floors of a pocket, and the room beside the walls of a contour |
| `src/core/cam/proposals.h`, `order.h` | Which operations a part asks for, and the order in which they are cut |
| `src/core/cam/space.h` | An area between closed contours of lines and arcs, and the contours at a distance from its edge |
| `src/core/cam/path.h` | `clear` for pockets, `follow` for contours, `unreached` for what a bit leaves |
| `src/core/cam/tabs.h` | Where the tabs stand and over which stretch the bit is lifted |
| `src/core/cam/toolpath.h` | The path of one operation with its problems, warnings and time, and the store of paths |
| `src/core/cam/depth.h` | The depth of a cut from the top of the blank, and what a typed one means |
| `src/core/cam/toolpaths_view.cpp` | The [view `toolpaths`](document.md#views) |
| `src/shell/cam_paths.h` | Asks for the paths on another thread, and drops an answer that is out of date |
| `src/shell/toolpath_layer.h` | The lines and crosses in the 3D view |
| `src/shell/cut_shape.h` | The part of the panel that shows what is cut, the side and the tabs |
| `src/shell/cut_depth.h` | The depth in the panel, with the lines that say from where it counts |

A path is never saved. The project keeps the faces, the bit and the settings of an operation, and the path is worked out from them again.

## Which cuts a part asks for

One step of the history gives one operation, so a pattern of slots is one pocket. A step counts when the setup reaches its shape from above.
What looks down is listed for the other side and gets no operation. Holes, countersinks and engraving [get an operation too](hole-and-line-toolpaths.md), and [pin holes](two-sided-jobs.md) come with the pins.
A new operation has no bit until the member picks one.

The order is pin holes, facing, pockets, openings, holes, countersinks, engraving, outline. A move that would put the outline before another cut, or anything before the
pin holes, is refused with the reason. The outline is proposed in the last setup only, because the part is loose afterwards. While the only setup leaves shapes for the other side, the outline waits.
It is also not proposed when the blank has no margin around the part.

Operations hold their faces by the lasting names of the [model history](document.md). When the shape changes, the cut follows. When it is gone, the operation
is marked as a problem and keeps its bit and settings.

## From where a depth counts

Every depth counts **from the top of the blank as it lies on the machine in that setup**: in the panel, when it is typed, in the list of operations and in messages (R-CAM-040).
The line under the field says so. When the part begins lower, it also says how much lower, and how deep the cut goes into the part: with 2 mm of blank above
the part, "8 mm" is 6 mm into the part.

Before #423 the panel showed the depth from the top of the blank, and a typed one counted from the top of the part. Typing the number that was shown then cut deeper, by as much as the blank is higher than the part.

- **Why the top of the blank.** It is there before anything is cut, so a member can measure it with a caliper and touch the bit off on it. The zero usually lies there, and how deep a bit reaches counts from there too. The top of the part is still inside the wood.
  With the zero at the underside of the blank, depths count from the top all the same.
- **A part that is turned over.** The side that lies up in that setup is the top. The same pocket can therefore have another number when the blank is thicker on one side than on the other.
- **After facing in the same setup** the numbers stay as they are: they count from the blank as it was at the start of the setup, not from the new surface.
- **In the next setup** they count from what is left, see [below](#what-the-setups-before-leave).
- **The depth of facing** is what it takes off; a smaller number leaves some above the part.
- **Cuts through the part.** The number includes the 0.5 mm that the bit goes out below the blank. A number between the underside of the part and that end is refused, because the bit would go deeper than it says. Typing exactly where the part or the blank ends means "through".
- **Countersinks and engraved lines** show their depth and take none: it follows from the screw head or the width of the line, and from the bit.
- **V-carve.** The number is the deepest that the bit may go. In a narrow shape it stays higher, and the list has the depth that is really reached.

A project keeps a typed depth as the distance below the top of the **part**, as it always did. So an older project cuts as deep as before and only shows another number, and a blank that gets thicker does not change how deep a pocket is in the part.
Commands give the depth from the top of the blank as `depthFromBlank`, and `settle_depth` works out what is kept. A number that equals the shown one within the rounding of the display (0.005 mm or 0.0005 in) keeps what is there.

### What the setups before leave

Before #425 every setup counted on the whole blank. Facing that took 3 mm off in Setup A was not known in Setup B: an outline from below, with its zero on the new top, went 3 mm deeper than planned, into the table.
Now a setup starts from the blank as the setups before it leave it (R-CAM-040 C6). `remaining` works that out, and the depths, the paths, the moves above the blank, the length the bit has to have, the zero, the blank in the view and the messages all use it.

- **What makes the blank thinner:** all cuts together that are switched on and have a path. `CutBlank` keeps the ways of the bits as they are, so a corner that a round bit does not get into stays. A side of the blank ends where the highest wood of it still stands. Two pockets that clear the face together count like one facing, also when they are in different setups. A pocket inside the face, a hole or an outline changes nothing, because wood of the old height stands beside it.
- **Different depths side by side:** the highest wood counts, because the blank lies on it when it is turned over.
- **When it is not certain.** The blank may lie at a slant, or lower, when only a strip at one edge or a sliver still stands high, when the part was cut loose from a higher frame, or when a cut that could lower the face has no bit or no path yet. The setup then says so, for example: "How thick the blank is now is not certain: Right in setup A has no bit yet. This setup counts on 12 mm, and it may be up to 15 mm. Measure it before you cut." It counts on the thin blank with the zero on top and on the thick one with the zero at the underside, so a wrong thickness only makes cuts too shallow. Wood counts as something to lie on when it stands all round the middle and is at least 2 mm wide.
- **It is an assumption.** The program does not know what was really cut. So the setup says: "Cut first what comes before: Face in setup A takes 3 mm off the blank. This setup counts on the 12 mm that are left." The line under a depth says it too. Who leaves the facing out and cuts Setup B all the same gets cuts that do not fit the wood.
- **The zero** is read on what is left. When a setup before cuts away the wood it lay on, or may do so, the setup says so and asks for another place or the underside.
- **Tabs.** A facing from the other side can take the tabs off that hold a part. The setup says when it does, or how much of their height is left. The program does not forbid it.
- **How it is worked out.** `CutBlank::outermost` divides the plan of the blank into squares and looks closer only where a square can still hold the highest wood. It remembers one place where wood of the old height stands, and searches again only when a cut reaches that place. As long as no side can come off, the paths are not needed at all. On one shared Mac, 35 pockets in a part of 1200 by 600 mm took 0.36 s. This runs beside the window, except when a command needs it at once.
- **When something changes** in a setup before (its depth, on or off, deleted, another order), the later setups are worked out again. The key of the job changes, so a simulation or posted files count as out of date.
- **Older projects.** As long as wood of the old height stands all round after the setups before, every path stays as it was. Otherwise the paths of the later setups change: they were wrong before. The project tells it by the message above.

## How a path is worked out

### The offset

The middle of the bit has to stay its radius away from the wall. `Space::inset` works out that line from the lines and arcs of the edge. Each
way round is measured from the edge itself, never from the way before it, so small errors do not add up, and an arc stays an arc.

This is HackCAD's own code. Clipper2 had been planned for it and was not added. It works on polygons, so arcs would have become short straight pieces, and it would have been
one more library to carry.

### Pockets

- The layers are equal, and none is deeper than the depth per pass. That number is the published one of the bit for the material, or the one the member typed.
  Without either the operation asks for it and has no path. A cut deeper than the cutting length of the bit is refused.
- Each layer is cleared from the inside out. The ways lie 40 % of the diameter of the bit apart; 5 to 90 % can be typed. Above half a bit extra ways are added where thin peaks would stay.
- The way down is a ramp of 3 degrees at most. The bit goes straight down only when it is marked as one that cuts straight down and there is no room for a ramp.
- Where a pocket is open at the side of the part, the bit runs out over it.

### Contours

- The bit runs outside around the part and inside in an opening. **Side** can change it; a side on which the bit would cut into the part is refused.
- A cut through the part ends 0.5 mm below the blank.
- The bit goes down along the cut on a ramp of 3 degrees at most, once round for each layer, and leaves up along the cut.

### Tabs

- A cut that frees a piece gets four tabs, 6 mm wide and 2 mm high, but never higher than half of the blank. They stand evenly spaced and out of the corners.
- The width is what stays on the part: the bit is lifted earlier and comes down later by its radius.
- When the usual tabs do not fit, there are fewer. Tabs that a member typed and that do not fit are refused.
- With no tabs the operation keeps a warning: the part comes loose at the end of the cut.

## What the bit cannot reach

A narrow place is marked where it is narrowest, with its width. An inside corner is marked with the size of bit it needs. When the bit fits nowhere, there is no path, and the
operation says how wide the widest place is and to use a smaller bit.

A slot exactly as wide as the bit is cut. For that the path may run up to 0.002 mm into the wall, a tenth of the 0.02 mm that R-CAM-010 allows.

## Keeping up with the model

`PathStore` keeps the last 256 paths, each under a key of everything it comes from. A change elsewhere in the part leaves the key as it was, so only the affected operations
are worked out again. A newer change stops a calculation that is still running, and a stopped one gives no path. While a body is being dragged and its rebuild waits, nothing is read.

Measured on one recent Mac with the router table top: 0.44 s until the paths are there again after the width of a slot changed. R-CAM-012 allows 2 s.

## Known limits

- **Never run on a machine.**
- **Only flat bits** cut a pocket or a contour. Ball noses and V bits are refused with the reason.
- **Time is rough.** It counts feed and distance, and the moves above the blank at the highest feed of the machine. It does not count speeding up and slowing down or changing bits.
  A bit without a published chip load has a path but no time.
- **A piece of 3/4 in** needs 19.55 mm of cutting length to be cut through, 0.5 mm more than its thickness. A bit with a cutting length of 3/4 in does not do it.
- **One narrow slot stops its pattern.** A pattern of slots is one operation; when the bit does not fit in one of the slots at all, the whole operation is a problem.
- **Faces only.** The view offers faces for a cut, not single edges.
- **An outline moves only with pins.** A second setup that is added with pins takes the outline over. Without pins the outline stays in its setup.
- **Tabs cannot be dragged** along the outline, and their places are not shown one by one in the panel.
- **The warning about missing tabs** stands on the operation only, not on the setup sheet.
- **Lying on the part's own steps.** A part that is turned over onto its own higher half, or onto a boss, may tilt. The setup does not say so.
- **Loose by two outlines.** A part that two outlines from both sides free together is not noticed as loose, only one outline through the blank without tabs. A zero on a frame that was cut loose is not noticed either.
- **Tabs and other cuts.** Only facing from the other side is checked against the tabs, not a pocket or a hole there.
- **The order of setups** cannot be changed in the window.
- **Clamps do not bend a path.** The path does not go around a clamp; the [simulation](toolpath-simulation.md) finds where it comes too close to one that was entered.
- **Creating a job** with the cuts of its model held the window for about half a second with the router table top.

## Tests

| Test | What it checks |
|---|---|
| `space_test.cpp` | Offsets of known shapes, and of 400 random shapes with islands: everything far enough from the edge is enclosed, nothing else |
| `pocket_path_test.cpp` | Layers, ramps, islands, necks and slots; on 60 random shapes the bit clears all it can get to and never touches the wall |
| `contour_path_test.cpp` | Tabs at their full size; on 60 random shapes the part is whole, cut free and held by its tabs |
| `workpiece_test.cpp` | What is read from a body: open sides, ledges, overhangs, bevels, a turned part |
| `proposals_test.cpp`, `order_test.cpp` | The five operations of the router table top, the other side, the order and its refusals, a deleted shape |
| `toolpath_test.cpp` | Along every path in the router table top the distance to the part, measured by the kernel; settings, tabs, what is worked out again, stopping |
| `depth_test.cpp` | On random plates, blanks, setups and in all units the shown depth is typed back for every kind of cut and gives the same moves; another depth is cut as deep as it says; projects made before keep their depths |
| `setups_test.cpp` | Over all setups the bit is swept through a model of the blank, on random parts, blanks, zeros, flips and orders, also with steps on both sides and pockets that overlap or leave a rest: no cut into the part, no quick move through material, nothing lower under the blank than allowed; what changes when a facing changes; zero and tabs that were cut away |
| `blank_left_test.cpp` | What is left of a blank after cuts from both sides: 60 random sets of cuts against a sweep in small squares, slivers, corners, a large blank |
| `setups_together_test.cpp` | Two pockets like one facing with every flip and zero, two depths, a rest at one edge, a frame, a loose part, cuts without a path, the zero where cuts meet, eight cuts |
| `viewport_toolpath_test.cpp` | The CAM tab: lines, crosses, panel, what is left of the blank in a second setup, two quick changes, a drag |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The page: cuts from the model, pockets, contours, tabs (#92) |
| 2 | 2026-12-30 | Holes, lines and facing have a page of their own (#93) |
| 3 | 2026-12-30 | Depths count from the top of the blank, shown and typed (#423) |
| 4 | 2026-12-30 | A setup starts from what the setups before leave of the blank (#425) |
| 5 | 2026-12-31 | Pins, their holes and the outline in the last setup (#94) |
| 5 | 2026-12-30 | All cuts of the setups before count together; a thickness that is not certain is said (#427) |
