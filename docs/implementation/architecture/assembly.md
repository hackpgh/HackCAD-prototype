---
title: Assembly
---

# Assembly

How parts are placed any number of times and put together in sub-assemblies, and how the view stays quick with hundreds of them, as the
code on `main` is built (#102, #103). It implements R-ASM-001, R-ASM-002 and R-ASM-003 on the screen SCR-ASM-01, as part of A-ASM-1, and keeps each placing as M-ASM-1. How placed parts are joined so that they move
is on [Joints of the assembly](assembly-joints.md), how they are pulled apart and checked for clashes on [Explode and interference](assembly-explode.md), and how they are counted
on [Bill of materials](bill-of-materials.md). How they are held in their places is on [Positioning parts](assembly-positions.md).

## What a member can do

- The tab **Assembly** (Ctrl/Cmd+2) shows what is placed. It starts empty: the parts in Model are the patterns, and **Insert** places one of them,
  or a sub-assembly, as often as needed. While Assembly is shown, Insert in the library places the library part here at once.
- A placed part is dragged over the ground, or up and sideways when the view looks from the side. The arrow keys, Page Up and Page Down move it by the display
  step, with Shift by a hundred steps. Its properties have the position, the turns, the name and whether it is a reference.
- A change to a part in Model shows at every place after the next rebuild. The positions stay.
- **New sub-assembly** puts the chosen parts together: one row in the tree, such as "Gantry · 24 parts", and one piece to move. A double-click opens it
  where it stands, with the rest dimmed; Esc closes it. The same sub-assembly can be placed again, and a change in it shows at every place.
  **Dissolve** takes it apart, and its parts stay where they are.
- When the part behind a placing is deleted, the place is kept: a dashed box with a triangle and the name, "1 missing" in the status block, and
  **Use another part** in the properties.
- **Joint** joins two parts, so that a drag moves them only as the joint allows ([Joints of the assembly](assembly-joints.md)).
- **Explode** and **Interference** pull the parts apart and find those that are in each other ([Explode and interference](assembly-explode.md)).
- **Motion** moves the mechanism to test it, with curves and a check for collisions ([Motion studies](motion-studies.md)).
- **Print BOM** lists what to make and to buy, and the chips above the tree show only some processes ([Bill of materials](bill-of-materials.md)).
- **Export assembly** saves a STEP file with every part once and all its places. The sub-assemblies are not in the file: all places are in one list.

## How the parts fit together

```mermaid
flowchart TD
  commands["insert_instance, set_instance, move_instances, delete_instances<br/>create_assembly, regroup_instances, dissolve_assembly"] --> model["Model: instances, assemblies<br/><small>two flat lists</small>"]
  model -->|"view assembly"| list["AssemblyList<br/><small>instances, sources, places</small>"]
  bodies["Bodies of the parts, made once"] --> scene["assembly_scene<br/><small>mesh + placement for every place</small>"]
  list --> scene
  scene --> work["AssemblyWork<br/><small>open, chosen, simplified</small>"]
  work --> view["Viewport"]
  work --- picks["AssemblyPicks: pointer and keys"]
  work --- tree["AssemblyTree"]
  work --- bar["AssemblyBar"]
  work --- fields["AssemblyProperties"]
```

| File | What it does |
|---|---|
| `src/core/assembly/instance.h` | What the project keeps of a placing and of a sub-assembly |
| `src/core/assembly/instances.h` | The ways to every part through the sub-assemblies, loops, sources that are missing |
| `src/core/assembly/instance_commands.h` | The seven commands |
| `src/core/assembly/instance_views.cpp` | The view `assembly` |
| `src/render/placement.h` | `Placement`, a turn and a shift, and `Placed`, a mesh with where it stands |
| `src/core/assembly/mate*.h`, `solver.h` | The [joints](assembly-joints.md) |
| `src/shell/assembly_mode.h` | The workspace: tab, hint, status, properties, STEP file |
| `src/shell/assembly_work.h` | What is open, chosen and simplified, and the commands that the window gives |
| `src/shell/assembly_scene.h` | What is drawn for it |
| `src/shell/assembly_picks.h`, `assembly_tree.h`, `assembly_list.h`, `assembly_bar.h`, `assembly_properties.h` | Pointer and keys in the view, the tree, the answer of the view `assembly`, the toolbar, and the properties |

## What the project keeps

```json
"instances": [{"id": "inst-1", "name": "Y rail", "kind": "part", "source": "part-2", "at": [1,0,0, 0,1,0, 0,0,1, 0,40,0], "mode": "part"}],
"assemblies": [{"id": "asm-1", "name": "Gantry"}],
"mates": [{"id": "mate-1", "type": "slider", "...": "see Joints of the assembly"}]
```

An instance has no geometry: its source, the three rows of its turn and its shift in mm, measured in its parent. The parent is the **sub-assembly**, not one
of its placings, so a sub-assembly that is placed twice has its members once. What is seen is told apart by its way: `inst-4/inst-2` is the member
`inst-2` in the placing `inst-4`. A face at a place is that way with the lasting name that the face has in the part, so it stays the same face when the part is
rebuilt; the joints name faces like this. `grounded` marks the instance that stays still, and `loose` one whose automatic joint was deleted.

- An assembly cannot be placed inside itself. The command says the chain, such as "Gantry, in Frame, in Gantry".
- A sub-assembly is gone when its last placing is deleted. IDs are never given twice.
- A deleted part does not delete its placings. They come back when the deletion is undone, or get another part.
- A placed part shows all bodies of the part, at the size of the part. For two sizes of a library part, insert it twice in the project.
- A hidden instance is not drawn but is exported; a reference is drawn but not exported.

## One mesh, drawn many times

A body in a scene is a `Placed`: a shared mesh and a placement. The lighter meshes of the mesh and its buffers on the graphics device exist once for
all places. Picking turns the ray into the place of the part instead of turning the mesh. The exploded view of the plan set, library parts while they are
placed, the test plate and the variants are drawn the same way. Each place is still one drawing call; the graphics device is not asked to
draw many places in one call.

A sub-assembly is drawn **simplified** when it is folded in the tree, nothing in it is chosen or open, and something else is. Its parts then
use the lightest of their meshes that keeps their size within 1 %; the status block says "Simplified: Gantry". Files always come from the exact shapes in the
core, never from what is drawn.

## Measured

`assembly_scale_test` places 500 parts of 40 sources, 4,248,000 triangles in 40 meshes, turns the camera for 10 s and then drags one part for
5 s. Five runs on 2026-12-28, each without another test of the same build beside it, on an Apple M5 Pro with 18 cores and macOS 27.3, with a RelWithDebInfo build. Other
builds kept the computer busy: the load average was 27 to 49. A frame is drawn at 1920 x 1080 and read back into memory, which a window does not do.

| | Median of a run | 95 % within | Longest | Within 33 ms |
|---|---|---|---|---|
| A frame while turning | 8.0 to 9.2 ms | 9.6 to 12.4 ms | 27.4 ms | 100 % in every run |
| A step of a drag, #102, with lighter meshes | 8.8 to 10.5 ms | 11.4 to 19.8 ms | 153.3 ms | 99.1 % in one run, 100 % in four |
| A step of a drag along a slider, #103, one run | 9.7 ms | 11.7 ms | 45.3 ms | 99.4 % |
| The same in a second run, beside other work on the computer | 11.2 ms | 17.8 ms | 87.5 ms | 99.5 % |
| Letting go of the part | 103 to 163 ms, once in a run | | | |
| Placing one more, the last 50 of 500 | 75 to 163 ms | | | |

While the camera turns, all 500 parts are drawn with their lighter meshes, about 500,000 triangles in a frame. The numbers are therefore those of the
drawing with levels of detail, not of four million triangles at once.

The drag of #102 was measured without the event loop of the window. The timer that ends the movement of the camera therefore never ran, and the parts were drawn with
their lighter meshes, which a real drag did not do. With the event loop a step took 74 ms in the middle, because all four million triangles were drawn. Since #103 a drag
counts as a movement of the scene (`Viewport::sceneMoves()`) and uses the lighter meshes too; the rows of #103 and later are measured with the event loop.

The first runs showed about 130 s for placing the 500 parts: as long as the member had not moved the camera, every new part framed the whole model
again by each of its points. More than 50 bodies are now framed by the corners of their boxes, and the five runs took 37 to 79 s. What is left is mostly
the panels that read the whole project after every change, whatever it was.

### Display modes and parts in front

With #107 the same test also turns and drags while a chosen part has others in front of it, in x-ray and in wireframe. The programs before #107 (with
#103) and after it ran by turns, three times each, on 2026-12-29, on the same computer. Which one went first changed, because the first
order had shown a difference that was only the order. The load average was 10 to 20.

| | Median of a run | 95 % within | Longest | Within 33 ms |
|---|---|---|---|---|
| Turning, before #107 | 12.6 to 15.1 ms | 16.9 to 19.2 ms | 24.3 ms | 100 % |
| Turning, after #107 | 12.9 to 14.9 ms | 16.6 to 19.0 ms | 27.2 ms | 100 % |
| Dragging along a slider, before #107 | 14.9 to 15.1 ms | 19.0 to 20.0 ms | 85.0 ms | 99.4 % |
| Dragging along a slider, after #107 | 14.4 to 17.2 ms | 18.3 to 21.2 ms | 118.0 ms | 98.5 to 99.3 % |
| Turning with 3 to 6 parts in front see-through | 12.8 to 13.2 ms | 18.8 to 20.1 ms | 25.0 ms | 100 % |
| Dragging with parts in front see-through | 12.7 to 14.6 ms | 17.2 to 18.5 ms | 24.3 ms | 100 % |
| Turning in x-ray | 20.0 to 21.9 ms | 25.2 to 26.6 ms | 31.8 ms | 100 % |
| Dragging in x-ray | 19.5 to 26.4 ms | 23.4 to 34.0 ms | 47.8 ms | 93.1 % in one run, 98.0 and 99.6 % in two |
| Turning in wireframe | 12.5 to 14.5 ms | 16.8 to 18.6 ms | 24.9 ms | 100 % |
| Dragging in wireframe | 14.3 to 15.8 ms | 18.5 to 20.2 ms | 32.5 ms | 100 % |

- **X-ray is the slowest**, about one and a half times the time of the normal display, and comes near the limit of 33 ms (R-ASM-003 C3) when other
  programs use the graphics chip too. One of these runs did not hold it, and neither did one of an earlier three, while turning at a higher load. Three quarters of a picture are spent waiting for the graphics chip,
  which mixes every face with all those behind it. The test therefore takes the best of three runs in x-ray and wireframe.
- The parts in front are known 16 to 18 ms after a turn (R-VIEW-008 C3 allows 100 ms). The first step of a drag is the longest one. The first search for parts in
  front runs beside it and adds about 10 to 30 ms, once.
- Placing one more part, the last 50 of 500, took 94 to 106 ms after #107 and 89 to 98 ms before it; at a load average above 30 it was 147 and 110 ms.
- Letting go took 60 to 65 ms after #107 and 92 to 102 ms before it. The two are not the same work: the test after #107 has the part dragged several times before.

Not measured: the minimum hardware, Windows and Linux.

## Limits

- A part inside a closed sub-assembly cannot be moved from outside, also when its joints would let it move (R-ASM-002 C3).
- Boards and parts of other project files cannot be placed. A project that has such an instance keeps it and shows it as missing.
- A part cannot be dragged into the assembly out of the tree or the library.
- Drawings, the cut list of woodworking, the plan set and the print bed go by the parts in Model, not by how often they are placed. The [bill of materials](bill-of-materials.md) goes by
  the placings.
- Placing, moving or deleting takes a noticeable moment in a project of 500 parts: about a tenth of a second.
- A drag has no snapping, and turning is done with the fields in the properties.

## Tests

| What | Where |
|---|---|
| R-ASM-001 TC-1 to TC-3, R-ASM-002 TC-1 to TC-3, R-ASM-003 TC-3 as far as the STEP file | `tests/core/instances_test.cpp` |
| Files with places and sub-assemblies, read back | `tests/core/import_test.cpp` |
| Placed meshes against moved copies: picking, boxes, cuts, ghosts, lighter meshes | `tests/render/placement_test.cpp` |
| R-ASM-002 TC-4, R-ASM-003 TC-2, the workspace | `tests/shell/assembly_test.cpp` |
| Joints | [Joints of the assembly](assembly-joints.md#tests) |
| Explode, interference, bill of materials | [Explode and interference](assembly-explode.md#tests), [Bill of materials](bill-of-materials.md#tests) |
| Motion studies | [Motion studies](motion-studies.md#tests) |
| R-ASM-003 TC-1, C3 with a slider, and the speed of see-through parts, x-ray and wireframe | `tests/shell/assembly_scale_test.cpp` |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The entity of a placing and the rest of the window files (audit, #402) |
| 2 | 2026-12-30 | Explode, interference and the bill of materials have pages of their own (#104) |
| 3 | 2026-12-31 | Positioning has a page of its own (#105) |
| 4 | 2027-01-01 | Motion studies (#111) |
