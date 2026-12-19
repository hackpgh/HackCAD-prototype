---
title: Fillets and chamfers
---

# Fillets and chamfers

How Fillet and Chamfer work in the window and in the core, as the code on `main` is built (#40). They implement R-FEAT-010 (fillets in
groups of edges), R-FEAT-011 (chamfers by distance, two distances or angle) and R-FEAT-012 (smooth corners and what went wrong) on the
screen SCR-MODEL-06, and are built like the other model tools of [Extrude, Revolve, Sweep and Loft](model-tools.md) and
[Holes and threads](holes.md): a `ModelOperationMode` with a panel and a live ghost, one command, one step that is rebuilt as
[Rebuilding the model](rebuilding.md) says.

## From a click to a step

```mermaid
flowchart TD
  pick["Click on an edge of a body<br/><small>render::Scene::pick()</small>"] --> view["edge_pick view<br/><small>the edge and, with Tangent chain, those that go on from it</small>"]
  view --> mode["EdgesMode<br/><small>a ModelOperationMode; tools edges (F) and chamfer (C)</small>"]
  mode --> panel["EdgesPanel<br/><small>groups, sizes, Same as, kind, corners, type, flip</small>"]
  mode --> badges["Badges in the view<br/><small>the letter of the group beside each edge</small>"]
  mode --> ghost["PreviewGhost<br/><small>blue; red with the reason</small>"]
  panel -->|"Enter or OK"| cmd["add_fillet or add_chamfer"]
  cmd --> doc["core::Document<br/><small>a step fillet-N or chamfer-N</small>"]
  doc --> worker["eval::Worker<br/><small>model_rounds.cpp, kernel</small>"]
```

A click on an edge puts it, and with Tangent chain on every edge that goes on from it without a kink of more than 0.1°, into the active
group; a click on a picked edge takes it out, and a group left without edges goes while the others keep their letters. Add group starts
the next letter; Inside corners takes every inside edge of the body (the view `inside_edges`). Each picked edge is drawn in its group's
colour with a small badge of its letter beside its middle, so the edge itself stays free to be clicked; dragging a badge onto another moves
the edge to that group, and a click on a badge makes its group the active one. One undo step per tool run: Enter or OK sends one command and
selects the new step; Esc or Cancel sends nothing. F and C, or the two buttons at the top of the panel, switch between Fillet and Chamfer
and keep the edges, groups and values.

## In the shell

| File in `src/shell/` | What it does |
|---|---|
| `edges_mode.h` | `EdgesMode`: the tools `edges` (key F) and `chamfer` (key C), one mode (`alsoBuild()` of `ModelOperationMode`). Asks the core for the edges of a click (`edge_pick`) and the inside edges (`inside_edges`), draws the picks and their badges, drags the badges, and hands the panel's arguments to the ghost through `preview()`. When one of the two tools ends and the other starts at once, the picks stay. Listed once in `buildModes()` (`workspace_modes.cpp`) |
| `edges_panel.h` | `EdgesPanel`: Fillet or Chamfer, a row for each group with its badge, its count, its size (a value or a parameter's name) and Same as (E1, E3), Add group and Inside corners (E2, E5), Tangent chain, on (E4), Corners, Standard or Smooth blend (E6, fillet), Type and Flip side (E7, E8, chamfer), and `groupBadge()`, the badge both the rows and the view draw. It builds on `operation_panel_parts.h` as the other panels do |
| `model_operation_mode.h` | `alsoBuild()`, a second tool for the same mode, and `partOf()`, the part of a body, which Hole uses too |

## In the core

| File in `src/core/` | What it does |
|---|---|
| `features/round_commands.cpp` | The module `rounds`: `add_fillet`, `edit_fillet`, `add_chamfer`, `edit_chamfer`, and the views `edge_pick` (an edge and its tangent chain, by name and by number in the mesh) and `inside_edges`. The groups are checked together: letters A to Z, an edge in one group at most, Same as only to a group of the step and never in a circle. Adding and changing a step whose sizes may be formulas is shared with the other tools: `add_step()` and `edit_step()` of `shape_commands.h` |
| `eval/model_rounds.cpp` | `read_rounds()` finds the edges again by their names after every rebuild, and with Tangent chain on, the chain that goes on from each of them. `fillet()` rounds the groups one radius after the other, the largest first (Standard), or all in one go (Smooth blend); a blend that fails while the standard corners work is the error `blend_failed`, whose fix is "Use standard corners." `chamfer()` bevels each group by its type, its first face swapped by Flip side. A size too large for an edge names the edge, the size and the room beside it, and offers half of that room ("Try 1.5 mm"). `set_blend()` lets a test put a failing blend in the place of the kernel |
| `kernel/round.cpp` | `round_sized()` and `bevel_sized()`: one OCCT operation for all edges with their sizes, and a failure that says which edge, the error `too_large` or `cannot_round`, and the room |
| `kernel/edges.cpp` | `tangent_chain()`, `inside_edges()` (where the material turns more than 180°), `room_beside()` (the smallest width of the two faces at an edge) and `seam_of()`, how smoothly a face joins its neighbours, for tests |
| `eval/steps.cpp` | The entries `fillet` and `chamfer`, version 1, sizes `sizeA` to `sizeZ` and `size2A` to `size2Z`, placed onto the body of their edges |

The faces a step makes are named after the edge that was picked: `fillet-1/(a+b)/round`, of a chamfer `/bevel`, at a corner where rounds
meet `/corner`.

## Tests

| Test | What it holds |
|---|---|
| `tests/core/fillet_test.cpp` | Groups rounded together whatever their letters, Same as and parameters, Inside corners at the roots of a rim and a rib, a tangent chain that follows the outline (R-FEAT-010 TC-1 to TC-3); the three chamfer types, the label tab and Flip side (R-FEAT-011 TC-1 to TC-3); one patch for each smooth corner, and what went wrong names the edge, the size and the room (R-FEAT-012 TC-1, TC-2) |
| `tests/shell/viewport_fillet_test.cpp` | The tool in the window: badges dragged between groups and an edge clicked away (R-FEAT-010 TC-4), Flip side and the switch to Fillet and back (R-FEAT-011 TC-3), a round too large is red and Enter does nothing (S2); also at 200 % |
| `tests/shell/screens/model_fillet.cpp` | The screen SCR-MODEL-06 against its mockup ([Screens and mockups](screens.md)), Fillet and the state `chamfer` |

## Known limits

- Rounding a corner of a sketch later renames the region it closes (R-SKT-011 C3 names a region from its entities, and the new arc is
  one), so the extrude, its edges and the fillet on them lose their names: R-FEAT-010 TC-3's last part is not met.
- A double-click on an edge does not take its whole loop yet, and Shift is not needed: every click adds (SCR-MODEL-06 I1).
- When a size is too large, all picked edges turn red, not only the one that fails; the panel names that one.
- A step that exists opens again in the panel with its edges and sizes (#34, [history](history.md#editing-an-earlier-step)); its edges show without the letter badges and outlines that picking gives them.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-18 | The page: Fillet and Chamfer with edge groups, their badges, the core module `rounds` (#40) |
| 2 | 2026-12-18 | A step that exists opens again in the panel (#34) |
