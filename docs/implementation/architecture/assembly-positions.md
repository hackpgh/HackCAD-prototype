---
title: Positioning parts
---

# Positioning parts

How whole parts are put in their places with the words of a sketch, such as "centred on" and "10 mm from", and how HackCAD tells which parts are still free, as the code is built (#105). It implements
R-ASM-011 and R-ASM-012 on the screen SCR-ASM-04, beside the [joints](assembly-joints.md) of the same assembly. A joint says how a part may *move*; a positioning constraint says where it *is*.

## What a member can do

- **Position** in the toolbar of Assembly, or "Position…" in the right-click menu of a part, opens the panel. The member clicks the part to position, then what to position it by. The panel shows the
  constraints that fit what is picked; **Show all** shows the others with what to select for them.

| Constraint | Select | It holds |
|---|---|---|
| Centre on | the part, then a part, face or opening | the part in the middle; an edge of an opening means the whole opening |
| Concentric | something round on the part, then something round on another one | one axis for both |
| Distance | the part or an edge of it, then a part, face or edge | a distance: straight, across, or up and down. To a straight edge it is measured straight across the edge |
| Align | the part, then the one to line it up with | both level, or one above the other |
| Equal spacing | two parts or more | a straight row with one distance; with three parts or more the field can stay empty, and they are spread evenly between the first and the last |
| Symmetric | the part, the one that it mirrors, then the part or edge in the middle | the part as the mirror image |
| Angle | the part or an edge of it, then what it is turned from | a turn in degrees |
| Lock position | one part | the part where it is |

- **What moves:** the part that is picked first, and alone if it can. The one with Stays still never moves. The first click on a part takes the whole part, by its middle; a second click on the same face takes
  that face; an edge or a hole takes itself.
- **Values** are numbers with units or formulas with parameters. Without a typed value a distance or an angle stays as it is measured. A minus puts the part on the other side.
- While a constraint is made, the parts stand in the view as they would stand with it. **Enter** adds it, **Esc** goes back one step.
- The list under **Constraints** says each one in words, "Display is centred on Screen window", with Edit, Turn off and Delete.
- **When two disagree** nothing moves, and the card known from sketches names both. It offers to remove one of the others, to keep the old value, or to only show the measured value.
- **States:** the panel says "✓ Placed", "Partly placed: can slide left and right" or "Free" for the chosen part, and the status block counts all of them: "6 placed · 1 partly placed · 2 free". In the view a free
  part is faint with dashed edges and the tag "free", and a partly placed one has a blue arrow for each way it can still go.
- **A drag** moves a part only in the ways that are still free, and takes along what hangs on it.
- When the picked opening or part is gone, the constraint turns red, the part stays, and **Pick again** takes something else.

## How the parts fit together

```mermaid
flowchart TD
  panel["PositionPanel, PositionMode<br/><small>picks, kind, value</small>"] -->|"mate_preview while it changes"| commands["placing_commands"]
  panel -->|"add_placing, edit_placing"| commands
  panel -->|"when two disagree"| card["PositionClash<br/><small>the card in the view</small>"]
  commands --> ends["placing_ends<br/><small>middle, line or axis of a pick</small>"]
  commands --> rules["placing_rules<br/><small>equations, words, what is gone</small>"]
  joints["mates, motion_links<br/><small>joints and links</small>"] --> solver["solver<br/><small>solver_rules, solver_free</small>"]
  rules --> solver
  solver --> states["placing_states<br/><small>placed, partly, free</small>"]
  states -->|"the view placements"| marks["PlacementMarks, tree, status block"]
```

In the code a positioning constraint is a **placing**, since "constraint" and "rule" belong to sketches there.

| File | What it does |
|---|---|
| `src/core/assembly/placing.h` | What the project keeps of one |
| `src/core/assembly/placing_ends.h` | What was picked: its middle, line or axis, and where that is after the part has changed |
| `src/core/assembly/placing_rules.h` | What the solver gets, how a new one brings its part, the sentences, and what happens when a part goes |
| `src/core/assembly/placing_commands.h`, `placing_views.h` | The commands and the view `placements`, listed in [Document](document.md) |
| `src/core/assembly/placing_states.h` | The state of each part and its free ways |
| `src/core/assembly/solver_rules.cpp`, `solver_free.cpp` | The equations of one constraint, and the free ways of a body as directions |
| `src/shell/position_mode.h`, `position_panel.h`, `position_rows.h` | The picks, the panel and its list |
| `src/shell/clash_card.h`, `position_clash.h` | The card, shared with the [sketches](sketch-rules.md#when-a-rule-clashes), and its place in the view |
| `src/shell/placement_list.h`, `placement_marks.h`, `way_arrows.h` | The view `placements` as the window reads it, and the marks in the view |

## One solver for joints and constraints

The specification had planned the sketch solver for this. PlaneGCS works in one plane and knows no joints. A part that has a slider *and* a distance would then belong to two solvers that undo each other's work, and
neither could name a contradiction between the two. So a constraint is a few more equations in the [solver of the joints](assembly-joints.md#the-solver):

1. A part that no joint leads to gets a link of its own: it may shift twice and turn once in the plane of its constraint, and keeps its depth. That is the rigid body on a plane which R-ASM-011 asks for.
2. Each constraint adds one, two or three equations between places and turns, for example "the middle of the display is on the middle of the window". Joints that close a loop, links and constraints are solved in the same steps.
3. A part with a joint keeps the movements of its joint, less what the constraint takes away. A slider with a distance stands still at that distance; a slider with "level with" still slides if its line is level.
4. More constraints than needed are fine as long as they agree.
5. When they cannot all hold, nothing moves. The smallest set in which none can be left out is searched, joints included, and that is what the card names.

A new constraint is first solved with only its first part free, and without a turn if that is enough. If that fails, everything free may go along.

**The plane** is that of the picked opening or round thing, otherwise that of the other constraints of the same part, otherwise the one that the view looks at.

**Joints that HackCAD made by itself** for touching parts are dropped from a part that gets a constraint, and are not made again for it. Joints that a member made stay.

## Which parts are free

The free ways of a part are what is left of its movements after all equations, joints and links included. They are named as people look at the plane: left and right, up and down, turn.

- The states count against the part that **stays still**, which is always placed.
- A group that hangs together but not on that part has one part that is **free** and takes the others along; the others are counted against it. So "2 free" means two things to place.
- The marks in the view are shown while the panel is open or when the open assembly has a constraint. Otherwise each part without a joint would be dashed in every project. The totals are always there; a state that no part has is left out.
- Marks are left out while Explode is in use. At most 40 tags and the arrows of 100 parts are drawn.
- Other parts of the program read the same states from `placements`, so a later automatic layout can see what it may move (R-ASM-012 C6).

## When a part changes

An end keeps the lasting name of its face or edge and its last place. After a change of a shape the window runs the upkeep that joints have, the ends are read again and the parts follow, inside the undo step of that change. If a name is not found, the
last place goes on holding and the constraint asks for a new pick. If a whole part is gone, the constraint holds nothing and stays in the list. If the part that it positions is deleted, it goes too. A formula that fails keeps the last value.

A constraint is not a step of the History. Making, changing, turning off and deleting it is one step of undo each.

## Measured

On 2026-12-31 on an Apple M5 Pro, RelWithDebInfo build, while other builds were running:

| | Time of a step |
|---|---|
| 50 parts with 100 constraints, one dragged (`placing_random_test.cpp`) | 5.1 ms |
| 500 parts, one with constraints dragged | 3.1 ms |

The minimum hardware, Windows and Linux were not measured.

## Limits

- **Free ways are counted where the part stands.** Two constraints that prevent a turn only together, and only at just this place, still say "can turn": a display that is centred and also 10 mm from an edge is such a case. A
  slightly different distance is then met by a turn of the part and not refused. An angle of 0° prevents that.
- A part held only by constraints shifts and turns in one plane. Its depth stays as it is; a joint or the properties set it.
- Equal spacing is a straight row, not a circle or a grid.
- A part inside a closed sub-assembly is positioned with the sub-assembly open. All copies of the sub-assembly follow.
- In the displays without shading only the tag marks a free part.
- Automatic layout does not exist yet; it can read the states.
- Nothing was tried by hand yet.

## Tests

| What | Where |
|---|---|
| R-ASM-011 TC-1 to TC-4 and R-ASM-012 TC-1 and TC-2 in the core; loops, joints on the same part, sub-assemblies and copies, off, gone, opening again | `tests/core/placing_test.cpp` |
| R-ASM-011 TC-5: assemblies at random, whose places and free ways are worked out a second time by arithmetic that does not use the solver; TC-6 | `tests/core/placing_random_test.cpp` |
| The equations alone, against the same kind of arithmetic; contradictions; time | `tests/core/rule_solver_test.cpp` |
| The panel, the picks, the card, the marks, drags, Pick again and undo in the window | `tests/shell/assembly_position_test.cpp` |
| The wording of SCR-ASM-04 | `tests/shell/screens/asm_position.cpp` |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-31 | First version (#105) |
