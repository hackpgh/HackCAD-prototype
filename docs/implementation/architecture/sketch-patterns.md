---
title: Patterns in a sketch
---

# Patterns in a sketch

How the tool Sketch pattern repeats shapes in a row, in a grid or around a point, how the copies follow, and what a sketch keeps of them. It realizes part
of A-SOLV-1, A-DOC-1 and A-UI-1, implements C2 to C8 of R-SKT-014 (since #166), and builds I24 of SCR-SKETCH-01 and E10, S10 and I8 of SCR-SKETCH-02.
Mirror is on [Changing a sketch](sketch-editing.md); the tool Pattern for features of a body is on [Patterns, mirror and combine](patterns.md).

## What a member can do

- **Repeat shapes.** Select them and choose Sketch pattern, or choose it first, click the shapes and press Enter. Three in a row appear at once.
- **Set the pattern.** While an original or a copy is selected, the panel has the section Pattern: a row or a circle, the direction or the centre, count,
  spacing or angle, and a second direction for a grid. The count includes the original. The numbers can be parameters and formulas.
- **Read the count.** "× 5" stands beside the last copy.
- **Change the original.** Every copy follows, also while it is dragged.
- **Break the link.** Right-click a copy ▸ Break link to the pattern makes it a shape of its own; the others stay linked, and the place stays free when the
  count changes. Break all links does it for all, and Remove copies leaves only the originals.

## Copies are laid, not solved

```mermaid
flowchart TD
  tool["SketchPattern<br/><small>tool, picks, × n, right-click</small>"] --> commands
  panel["SketchPatternPanel<br/><small>SCR-SKETCH-02.E10</small>"] --> commands["add_sketch_pattern, change_sketch_pattern,<br/>break_pattern_link, delete_sketch_pattern"]
  commands --> arrange["arrange()<br/><small>makes the copies that are asked for,<br/>removes the others</small>"]
  arrange --> solve["solve()<br/><small>the originals and everything else;<br/>a copy is a fixed shape</small>"]
  solve --> lay["lay()<br/><small>puts every copy where its original<br/>and the pattern say</small>"]
  lay -->|"a rule names a copy that moved"| solve
  lay --> done["the new sketch"]
```

A copy is an entity like any other, with an ID, so regions, dimensions, rules and features can use it. It is no unknown of the solver and has no rules of its
own: after each solve, `lay()` computes its place. So copies are never reported as free (C6), a long pattern costs nearly nothing, and no equation names a
number twice. A copy pushes what a rule ties to it, and nothing pulls the copy: a rule that would is refused with the reason.

When the count changes, a copy that remains keeps its ID, and with it the rules and features that use it. When an original is removed, its copies go; a
pattern without originals goes too.

| File | What it does |
|---|---|
| `src/core/sketch/pattern.h`, `pattern.cpp` | `lay()`, `arrange()`, adding, changing, breaking and removing, and the limits |
| `src/core/sketch/pattern_commands.h`, `pattern_commands.cpp` | The four commands, and the list `patterns` of the view `sketch` |
| `src/shell/sketch_pattern.h` | `SketchPattern`: the tool, the picks for a line or a centre, the label and the menu |
| `src/shell/sketch_pattern_panel.h` | `SketchPatternPanel`: the section in the right panel |

## What is saved

The sketch keeps the list `patterns`: ID, originals, for each direction angle or line, count and spacing, or the centre with count and total angle, and the
places that were broken out (`out`). A copy has `pattern` with the pattern's `id`, the entity it is a copy `of` and its `place`. `lastPattern` keeps a number from
being given out twice. Formulas are with those of the feature, under keys such as `pattern-1.count`. Files without patterns are as before.

## Speed

Measured by `sketch_pattern.a_thousand_copies_stay_quick` on a Mac (preset `mac-arm64`), with 1000 copies of a four-sided outline: adding the pattern and
solving take 0.003 s each, a step of a drag 0.001 s. Finding the regions of such a sketch takes about 0.4 s.

## Tests

| Test | What it checks |
|---|---|
| `sketch_pattern.a_grid_follows_its_original`, `around_a_centre`, `a_copy_is_broken_out` | TC-2, TC-3 and TC-5 |
| The other `sketch_pattern.*` | Parameters, saving and opening, undo, another count, deleting originals and copies, every kind of shape, directions along a line, dragging, speed |
| `viewport_sketch_pattern_test` | TC-4, and the tool, the panel, the picks and the menu in the window. Needs a graphics device, no display |
| `screens_test` | E10 of SCR-SKETCH-02 against its mockup |

## Known limits

- **Text** cannot be repeated, nor can a copy.
- **At most** 1000 places in a pattern and 10 000 copied shapes.
- **Another angle** than horizontal or vertical comes from a line that is picked; the panel has no field for it. A second direction that was not chosen stands at 90°.
- **Overlaps:** copies that lie exactly on their originals are refused. Copies that lie on other shapes are not noticed.
- **A parameter with an impossible value** leaves the pattern as it was; "× n" turns red and the section says why.
- **A centre line** that is repeated makes Revolve ask for the axis, as there are several.
- The tool is not in the command search.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-28 | The page: rows, grids and circles in a sketch (#166) |
