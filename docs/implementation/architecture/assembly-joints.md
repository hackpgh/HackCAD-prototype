---
title: Joints of the assembly
---

# Joints of the assembly

How placed parts are joined so that they move as the real ones do, as the code on `main` is built (#103). It implements R-ASM-004, R-ASM-005 and R-ASM-006 in the
panel DLG-ASM-01 and on the screen SCR-ASM-01, on the model that [Assembly](assembly.md) describes. The mount that comes with a
part (R-ASM-007) is on [Inserting library parts](inserting-parts.md#a-part-with-its-mount).

**Two things are called joint.** The joints of woodwork, such as a dado, cut wood and are described in [Joinery](joinery.md); their code is `src/core/joints`. A joint
of the assembly cuts nothing and says how a part may move. In the code it is a **mate**: `src/core/assembly/mate*`, the commands `add_mate` and so on,
and `src/shell/mate_*`. How one joint moves another is on [Links and motors](assembly-links.md).

## What a member can do

- **Joint** in the toolbar of Assembly, or the key M, opens the panel. The member picks a type, then in the view the part that moves, on an edge or a face, and then
  what it moves on. The part then sways once through a tenth of its range to show the movement; when the system asks for less motion, an arrow shows it. Enter adds the joint.

| Type | The panel says | Free movements | What can be picked |
|---|---|---|---|
| Fixed | holds the part still | none | a face, an edge, a corner, or two whole parts |
| Slider | moves along one line, like a drawer | Travel | a straight edge, a flat face, something round |
| Revolute | turns around one axis, like a hinge | Turn | something round, such as a hole or a shaft, or a straight edge |
| Cylindrical | slides and turns on one axis | Travel, Turn | something round, or a straight edge |
| Planar | moves across a flat face | Along, Across, Turn | a flat face |
| Ball | turns any way about a point | Tilt sideways, Tilt forward, Turn | a ball, a round edge, a corner |

One of the two picks has to suit the type; the other may be the whole part.

- **Limits:** every free movement can have a lowest and a highest value, as a number or a formula with parameters. **Same as first** joins the other
  chosen placings of the same part in the same way.
- **Dragging** a joined part moves it only as its joints allow, and it stops at a limit. What hangs on it comes along.
- **Offers:** a library part dropped on a placed part is shown in the hole, on the shaft or on the face under the pointer. Enter takes it, Tab shows the next, Esc leaves the part
  where it was dropped.
- **Automatic joints:** a loose part that touches another one is fixed to it, marked "added automatically".
- **Make it move**, in the properties and the menu of a part in Model, goes to Assembly and opens the panel with that part. An empty assembly gets every part first, where it stands in Model.
- **Stays still** in the properties chooses the part that never moves; otherwise it is the first one.
- The list **Joints of the assembly** under the tree changes and deletes joints. It says "not needed" and "cannot be held" where that is so. Above the joints stands a warning for each [lift mechanism](lift-check.md) whose springs do not fit.

## How the parts fit together

```mermaid
flowchart TD
  panel["MatePanel, MateMode<br/><small>type, picks, limits</small>"] -->|"mate_preview while it changes"| try["try_command()<br/><small>the command as a trial</small>"]
  panel -->|"add_mate, edit_mate"| commands["mate_commands"]
  drag["AssemblyPicks: a drag"] -->|"mate_preview of move_instances"| try
  drop["MateOffers: a dropped library part"] -->|"mate_offers, accept_offer"| offers["offers"]
  keep["MateKeeping: after each change"] -->|"mate_upkeep"| touching["touching<br/><small>loose parts that touch</small>"]
  try --> mates["mates<br/><small>sub-assembly to solver and back</small>"]
  commands --> mates
  offers --> mates
  commands --> frames["mate_frames<br/><small>line, plane or point of a pick</small>"]
  mates --> solver["solver<br/><small>rigid bodies only</small>"]
```

| File in `src/core/assembly` | What it does |
|---|---|
| `mate.h` | What the project keeps of a joint |
| `mate_frames.h` | What a picked face, edge or corner is good for, and where it is after the part has changed |
| `solver.h`, `solver.cpp` | Rigid bodies and what holds them. It knows no model and no shape. `solver.cpp` has the calls: settle, pull, drive, what contradicts and what is free |
| `solver_system.h`, `.cpp`, `solver_pose.h` | Behind those calls: the tree of the bodies with the equations of its loops and their solution, and the arithmetic of places and errors |
| `lists.h` | A place and a list of texts as JSON, for what is kept and shown |
| `mates.h` | What the solver gets of a sub-assembly, and what happens to joints when instances are moved, grouped or deleted |
| `mate_commands.h`, `mate_views.h` | The commands and the views, listed in [Document](document.md) |
| `touching.h`, `offers.h` | Automatic joints, and the offers for a dropped part |

`src/core/params/joint_limits.h` makes a limit a place for a formula like any other. In the window, `mate_panel` and `mate_mode` are the panel and its picks,
`mate_rows` the list, `mate_offers` the drop, `mate_keeping` the upkeep, `assembly_mates` reads the view `mates`, `make_it_move` is the button and `mate_notice` the message when a limit moved a part.

## What the project keeps

A mate has a lasting ID (`mate-3`), the sub-assembly it belongs to, its type, two ends, the values of its free movements and their limits. An end is a way to an instance
(`inst-4/inst-2`), the lasting name of the picked face, edge or corner, and a **frame**: a point with a z axis, which is the line or the normal, in the axes of the source part.

- **The values are kept**, not worked out from the positions. A file opened again stands exactly as it was saved, and nothing has to be solved for that.
- **The frame is kept as well as the name.** A joint therefore works while the shapes are still being rebuilt, and when the source part is missing.
  When the part has changed, the frames are read again and the parts are put together again, as part of the same undo step.
- The panel, the offers and the automatic joints read no shapes while a rebuild runs or waits, as during a drag in a sketch (R-HIST-016 C3). They read them when it has ended.
- With all values at 0 the parts stand as they stood when the joint was made. "Bring them together" moves the part so that both picks meet, and is on by itself when they are of
  the same sort.
- Joints go with their instance when it is deleted, and stay when only its source goes missing. Grouping and dissolving keep them.

## The solver

PlaneGCS, which solves sketches, works in the plane only, so the assembly has its own solver. It uses Eigen, as the
[sketch](sketch-solver.md) does, and no new library.

1. From the part that stays still, the joints make a tree. The place of a part is the place of the one before it and the free movements of the joint between them. A joint of the tree is therefore held exactly,
   whatever the values are.
2. A joint that closes a loop gives equations between those free movements. They are solved in steps that change the movements as little as possible, with no turn larger than 0.1 rad in a step.
   A mechanism thus goes on on the side on which it is, and does not jump to the mirrored solution (R-ASM-004 C4).
3. A limit that is reached is held for the rest of the solution. A drag is a wish that comes after the joints: the part goes as near to the pointer as they allow.
4. The [constraints that position parts](assembly-positions.md#one-solver-for-joints-and-constraints) are further equations of the same kind and are solved with the loops.
5. When a loop cannot be closed, nothing moves. Joints are then left out, first many and then one at a time, until a set remains of which none can be left out, and that set is what the member reads:
   "This slider and Fixed: Carriage on Rail contradict each other, so nothing was moved." (C5)

Each sub-assembly is solved on its own and is one rigid body where it is placed. There is no chance and no clock in the solver, so the same project gives the same positions every time. This was
tested on one computer only.

An automatic joint lets go of a part that the member moves by hand. A part that others hang on takes them along as one piece.

## Measured

On 2026-12-28 on an Apple M5 Pro with macOS 27.3, RelWithDebInfo build, while other builds were running. The solver alone (`tests/core/mate_solver_test.cpp`):

| | Time of a step |
|---|---|
| A four-bar linkage, 6, 30, 18 and 28 mm, turned once in steps of 5° and back; its loop stayed closed within 0.000001 mm | 0.017 ms |
| 500 parts, mostly fixed ones and sliders, one dragged | 0.14 ms |
| 500 parts with loops closed by cylindrical joints | 0.72 ms |
| A chain of 499 hinges, pulled at its end | 3.5 ms |

In the window (`assembly_scale_test`: 500 parts, 4,248,000 triangles, 1920 x 1080), a carriage dragged along its slider took 9.7 ms for a step in the middle, 11.7 ms or less for 95 % and 45.3 ms for the longest (a second run beside other work: 11.2, 17.8 and 87.5 ms);
99.4 % of 495 steps stayed within 33 ms. The minimum hardware, Windows and Linux were not measured.

## Limits

- [Positioning parts](assembly-positions.md), [Links and motors](assembly-links.md), [Printed gears](gears.md), [Belts and pulleys](belts.md) and [Motion studies](motion-studies.md) have pages of their own.
- A part inside a closed sub-assembly cannot be moved from outside ("movable from outside", R-ASM-002 C3).
- A [circuit board](circuit-boards.md) moves as one part, with the components on it: a potentiometer on it does not turn by itself. Joints follow its size, thickness and holes. An offer on a
  component never cuts it; an offer on the plate cuts the plate in 3D, as Insert does in Model, and the drawing of the board does not know that hole. Add holes for screws in the drawing.
- A breadboard, perfboard, stripboard or bus pattern board is only a drawing and has no body. It is not offered by Insert, joints, offers or "Make it move".
- Making, changing and deleting joints can be undone, but they are not steps of the History.
- Offers are made only for a library part dropped into the view, not for parts drawn in the project and not with the button Insert. They always make a Fixed joint, whose type can be changed.
- A hole that an accepted offer cut stays when only the joint or the placed part is deleted. Undo takes back both.
- A ball joint has separate limits for the two tilts and the turn, not one cone.
- "Make it move" is shown for a part that has a body.
- Nothing was tried by hand yet.

## Tests

| What | Where |
|---|---|
| The solver: each type, loops, limits, contradictions, 500 parts | `tests/core/mate_solver_test.cpp` |
| R-ASM-004 TC-1 to TC-4, R-ASM-005 TC-1 to TC-4, automatic joints (R-ASM-006), undo, opening again, a source that changes or goes; a joined face that is marked as machined; a breadboard, which cannot be joined | `tests/core/mate_test.cpp` |
| R-ASM-006, offers; joints on a circuit board | `tests/core/library/offers_test.cpp` |
| The panel, the list, drags, offers and Make it move in the window; beside the tool Mark as machined | `tests/shell/assembly_joints_test.cpp` |
| The wording of DLG-ASM-01 and SCR-ASM-01 | `tests/shell/screens/dlg_mate.cpp`, `asm_workspace.cpp` |
| R-ASM-003 C3: dragging a joined part among 500 | `tests/shell/assembly_scale_test.cpp` |

## Revision history

| Version | Date | Change |
|---|---|---|
| 7 | 2027-01-01 | Motion studies have a page of their own (#111) |
| 6 | 2027-01-01 | A warning for lift mechanisms in the list (#114) |
| 5 | 2026-12-31 | The solver also holds positioning constraints, which have a page of their own (#105) |
| 4 | 2026-12-30 | Belts have a page of their own (#110) |
| 3 | 2026-12-30 | Printed gears have a page of their own (#109) |
| 2 | 2026-12-30 | Links and motors are built and have their own page (#108) |
| 1 | 2026-12-30 | Which file reads the joints in the window (audit, #402) |
