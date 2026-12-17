---
title: Projected edges
---

# Projected edges

How edges of parts get into a sketch, how they follow their source, and what happens when it goes away. It realizes part of A-KERN-1, A-NAME-1, A-DOC-1 and A-UI-1, implements R-SKT-026 and R-SKT-027,
and builds E9, S6, I17 and I18 of SCR-SKETCH-01. How they take rules is on [Rules of a sketch](sketch-rules.md).

## From a click to a linked edge

```mermaid
flowchart TD
  click["Project, then an edge or a face<br/><small>SketchProject</small>"] --> view["hc_query: sketch_projection<br/><small>names of the edges, what would come, or why not</small>"]
  view -->|"pointer on it"| ghost["Shown in the view"]
  view -->|click| add["project_edges<br/><small>one undo step</small>"]
  add --> names["attach::project()<br/><small>name to edge, refusals</small>"]
  names --> shadow["kernel::project()<br/><small>edge to line, circle, ellipse, ...</small>"]
  shadow --> entity["Entity with reference and source"]
  change["Any later command"] --> follow["attach::follow_sources()"]
  follow -->|"the source or the plane changed"| refresh["attach::refresh()"]
  refresh --> entity
```

| File | What it does |
|---|---|
| `src/core/kernel/project.h` | `meets()`: which two faces meet in an edge. `project()`: what an edge becomes on a plane |
| `src/core/attach/projection.h` | Names of edges, `project()`, `refresh()`, `relink()`, `break_link()`, and `follow_sources()` for the document |
| `src/core/attach/projection_commands.h` | The commands `project_edges`, `relink_edge`, `break_link` |
| `src/core/attach/views.h` | The view `sketch_projection` |
| `src/shell/sketch_project.h` | `SketchProject`: the tool, its preview, and picking a new source. `linksOf()`: which shapes are linked, and which lost their source |

## What an edge becomes

| Edge, seen at right angles to the sketch | In the sketch |
|---|---|
| Straight | Line; a point when seen from its end |
| Circle or arc, parallel to the sketch | Circle or arc |
| Whole circle, tilted | Ellipse; a line when seen from the side |
| Anything else, also a part of an ellipse | Spline through 17 points of the edge. Close, not exact |

- **A face** gives all its edges in one step. Those that fall on something projected already are left out, such as the lower edge of an upright side, and the points at the ends of its lines.
- **One picked edge** is always taken, unless that same edge is in the sketch already.
- The result has `reference` set: the solver holds it fixed, no drag moves it, and rules and dimensions accept it. It bounds [regions](sketch-drawing.md#regions) unless it is construction.

## The link

`source` of an entity holds `feature` and `path`. The path is the two [faces](naming.md) that meet in the edge, sorted and joined: `extrude-1/line-2/side+extrude-1/region(line-1,line-2,line-3,line-4)/end`. The number of an edge is never stored,
so an edge that gets another number keeps its link. `hole` is kept for the name (`Motor hole 1`), and `part` only while the source is lost.

These are refused, with the reason in the hint bar:

| Edge | What the member reads |
|---|---|
| Of a body that is made from this sketch | This edge is built from this sketch |
| A face beside it has no name, or two edges have the same name | HackCAD cannot keep track of this edge yet |
| The line where a round face closes on itself | This line only closes a round face. Pick an edge between two faces |
| In the sketch already | This edge is projected already |
| While the body is [being rebuilt](rebuilding.md#who-may-wait) | The model is still being rebuilt. Try again when that is done. |

## Following the source

`Document` calls `follow_sources()` after every command, once the sketches have their planes. It looks only at sketches whose source feature changed or whose plane may have moved. Undo and redo restore the document as it was, with no new calculation.

```mermaid
stateDiagram-v2
  [*] --> linked
  linked --> linked: the source moved, the edge and what is tied to it follow
  linked --> lost: gone, divided, or of another kind
  lost --> linked: found again, or Pick a new source
  lost --> lost: stays where it was
  linked --> ordinary: Break link
  lost --> ordinary: Break link
```

- **Never a guess without a question.** An edge that was divided has several with its name. It is followed when exactly one of them has the neighbours of before, else it counts as lost. So does one that was a line and is a point now. When an edge is only [likely](naming.md#finding-a-part-again) the one, the shape stays and is marked until somebody accepts it.
- **In steps.** A distance in the solver has no side. After a long move a shape could end on the other side of an edge, so `refresh()` moves the edges in steps and solves after each.
- **Rules that cannot follow.** The projected edge goes to its source, the drawn shapes stay, and no rule is removed. `sketch::unmet()` names the rules that do not hold, and the sketch is shown as one whose rules disagree. When the source comes back, they hold again.

## When the source is lost

The edge keeps its place, its rules and its name. It is drawn in grey dashes with the mark of a broken link, and the hint bar counts such edges when the sketch is open. The card DLG-MODEL-01, opened with Fix…, shows [what is missing and what is like it](naming.md#repairing). A right-click offers two repairs:

| Repair | What it does | Refused when |
|---|---|---|
| Pick a new source | The next click on an edge gives the link. ID, rules and sizes stay; the drawing follows | The new edge is of another kind, is projected already, or the rules cannot hold on it. The text says which |
| Break link | Makes an ordinary shape with a Lock on it; a spline gets one on each point | Never. It works on a link that is whole too |

## Large sketches

With 200 projected edges, in a release build on an Apple M-series Mac:

| What | Time |
|---|---|
| Projecting a face with 200 edges, in the core | 97 to 100 ms |
| `refresh()` after a change of the source | under 1 ms |
| A drag step, at worst | 0.03 ms |
| Regions | 1.1 ms |
| A change of the model, in the window | 5 to 7 ms |
| The pointer over the model with the tool on, with the picture | 3 to 5 ms |

The time of `refresh()` does not include making the body.

## Tests

| Test | What it checks |
|---|---|
| `projection.*` in `tests/core/projection_test.cpp` | Every kind of edge, faces, other parts, refusals; following; renumbered, divided and deleted sources; undo, saving, numbers that are not given out again; both repairs; the time with 200 edges |
| `viewport_project_test`, three of its cases also at 200 % | The tool, its preview, dashes and marks in each theme, the motor that is deleted, both repairs, saving and opening. Needs a graphics device, no display |
| `closing_test` | The view or the mode deleted while the tool is on |
| `screens_test`, `appearance_test` | SCR-SKETCH-01 while a face is picked, with projected edges, and with lost ones |

## Known limits

- **Tested on blocks.** Since #29 an extrude makes any region of a sketch, so round holes come from the app; the tests of this page still use blocks, and pipes and divided edges bodies that the tests make.
- **Features that use a sketch (issue 29):** `follow_sources()` asks whether the source feature itself changed. It must then also ask for the features that this one is made from. `depends_on()` already follows them.
- **Under the pointer.** The model's own edge lies beneath the projected one. While the pointer is on it or on its face, its highlight fills the gaps between the dashes; the mark of the link stays.
- **In a narrow window at 200 %** the hint about lost edges is cut at its end, with "…".
