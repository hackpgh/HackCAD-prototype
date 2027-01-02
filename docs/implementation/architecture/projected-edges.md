---
title: Projected edges
---

# Projected edges

How edges of parts get into a sketch, one by one or a named feature at a time, how they follow their source, and what happens when it goes away. It realizes part of A-KERN-1, A-NAME-1, A-DOC-1 and A-UI-1, implements R-SKT-026, R-SKT-027 and
R-SKT-037 (without C1), and builds E9, S6, I17 and I18 of SCR-SKETCH-01 and DLG-SKETCH-04 (without picking a part in the tree, I1). How they take rules is on [Rules of a sketch](sketch-rules.md).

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
| `src/core/attach/outline.h` | `outline_of()`: the edges of its face that a sketch can catch |
| `src/core/attach/sources.h` | `Sources`: the body an edge is looked for in. `Changes`: which bodies a command may have changed |
| `src/core/attach/projection_commands.h` | The commands `project_edges`, `relink_edge`, `break_link` |
| `src/core/attach/views.h` | The view `sketch_projection` |
| `src/shell/sketch_project.h` | `SketchProject`: the tool, its preview, and picking a new source. `linksOf()`: which shapes are linked, and which lost their source |
| `src/core/attach/named_features.h` | `named_features()`: what a part offers by name. `edges_of_feature()`: the edges a feature made. The command `project_feature` and the views `named_features` and `feature_edges` |
| `src/shell/sketch_from_part.h`, `named_features_card.h` | `SketchFromPart`: the tool Project ▸ From part and its outline in the view. `NamedFeaturesCard`: the card DLG-SKETCH-04 |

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
so an edge that gets another number keeps its link. `hole` is kept for the name (`Motor hole 1`), and `part` only while the source is lost. `named` is the ID of the feature that [Project ▸ From part](#by-name-project-from-part) brought the edge in with; it is left out for an edge that was clicked.

These are refused, with the reason in the hint bar:

| Edge | What the member reads |
|---|---|
| Of a body that is made from this sketch | This edge is built from this sketch |
| A face beside it has no name, or two edges have the same name | HackCAD cannot keep track of this edge yet |
| The line where a round face closes on itself | This line only closes a round face. Pick an edge between two faces |
| In the sketch already | This edge is projected already |
| While the body is [being rebuilt](rebuilding.md#who-may-wait) | The model is still being rebuilt. Try again when that is done. |

## What a sketch catches of the body

A sketch on a flat face catches the corners of that face, the middles of its edges, the centres of its round edges and holes, and the edges themselves (R-SKT-010 C13).
`draw_shape` does it when `outline` is true, which the drawing tools of the window set.

1. `outline_of()` finds the edges of the face near the points of the new shape, as lines, circles, arcs and ellipses that are not in the sketch yet.
2. `Suggest` tries them after the sketch's own geometry, with the same reach and the same rules (joined, midpoint, on curve).
3. An edge that a rule holds on to stays, as projected construction geometry. The others are left out again.

- **It stays linked.** The point is tied to a projected edge, so it follows the body like every projected edge does, and Break link ends that. A point put on the
  place of the corner without a link would leave the same thin ledge at the next change of the body.
- **Exact.** The point has the coordinates of the edge, not of the pointer. A cut from 1e-6 mm beside the corner left a ledge; caught, it leaves none and the body can be meshed.
- **Not in the way.** Only the edges of the sketch's own face count, the sketch's own points come first, Alt catches nothing, and a typed size wins. The edges are construction, so they divide no region.
- **Quick.** 2.9 ms for a move of the pointer on a face with 104 edges on an Apple M-series Mac.

Not caught: edges of round faces and of other faces than the sketch's own, splines, and edges without a name that lasts. There is no mark before the first click, and
dragging a finished point does not catch the body.

**The body before the sketch.** A cut made from the sketch takes away the corner that the sketch is tied to. `Sources` therefore looks for an edge in the body as it stood
before the sketch, and in the present one only for an edge that a later step made (R-SKT-026 C10). `Changes` says which bodies a command may have changed: those of a part from its first
changed step on, so a change of an earlier step is followed too. A step after the sketch counts only when the body itself was made after it.

## By name: Project ▸ From part

The arrow beside Project opens a menu with **Edges and faces** (the tool above) and **From part**; a click on Project itself is still Project. From part is also
in the command search as "Project from part". With the tool on, a click on any face or edge of a part opens the card DLG-SKETCH-04 beside the click, a
`FloatingCard` with `Edge::Line` (a 2 px line round it in the accent colour). The card keeps the point of the part it was opened at
(`SketchFromPart::m_anchor`) and goes beside it again when the view gets another size; it stays inside the view, clear of the cube and
its buttons in the corner ([`keepClearOf`](window.md#a-card-over-the-view)), and in a low view its list scrolls sooner, down to one row:

| Part of the card | As built |
|---|---|
| E1, the part | A drop-down of all parts of the project, the clicked one chosen. A click on another part while the card is open lists that one in the same card. It is as wide as the card from the first moment on ([why that needs care](window.md#a-drop-down-that-changes-its-own-width)) |
| E2, the list | A check box per named feature, ticked when the sketch has its edges (S2). It scrolls above 280 px, or sooner where the view is lower |
| E3, the search | "Find a feature", only above 10 rows (C7); it hides the rows whose name does not have the text |
| E4, Done | Ends the tool, as Esc and Enter do. What is ticked stays |
| S1 | "This part has no named features · Click its edges or faces instead" in place of the list |

**What a part offers** (`named_features()`): its features in their order, but sketches and planes, those after the rollback bar, those switched off,
and those built from the sketch itself (C8). A hole, slot or pattern is always offered; another feature only when it has a name of the member's, not
the one HackCAD gave it (`Extrude 1`). A feature that made several regions or positions shows how many: `End holes (4)`.

**A tick** runs `project_feature` with the sketch, the feature and `on`. It finds the edges the feature made (`edges_of_feature()`: an edge belongs to the
feature that made the later of its two faces), names them as `project_edges` does, and projects them in one undo step, each with `named` set. Unticking
takes out every shape whose `named` is that feature, with its rules, in one step. Undo and redo fill the card again.

**The outline (C4).** While the pointer or the keyboard focus is on a row, the view `feature_edges` gives the edges by their numbers, and the tool draws
them 3 px wide in the accent colour over everything (`over`), so a feature behind another part shows through it. Measured in `viewport_named_features_test`:
the plate's guide slot, under a cover, has 12 edges; at the slot, 0 pixels have the accent colour before the pointer is on its row and 65 after, 300 at 200 %.

Refusals, in the hint bar or from the command:

| When | What the member reads |
|---|---|
| A click on nothing | No part is there. Click a face or an edge of one |
| The feature is built from this sketch | This feature is built from this sketch |
| It is not offered | This feature has no name of its own to project it by |
| Its edges are in the sketch already, by name | End holes is in this sketch already |
| None of its edges has a name | End holes has no edges that HackCAD can keep track of |

## Following the source

`Document` calls `follow_sources()` after every command, once the sketches have their planes. It looks only at sketches whose source body may have changed, by the step itself or one before it, or whose plane may have moved, also by a step before the one its face is named after (#428). `settle()` repeats this with the [places of the sketches](sketches.md#when-the-face-moves-or-disappears) until nothing changes. Undo and redo restore the document as it was, with no new calculation.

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
| `sketch_on_body.*` in `tests/core/sketch_on_body_test.cpp` | R-SKT-010 TC-11 to TC-13 and R-SKT-026 TC-8: exact places, only what is meant, following the body through its own cut and an earlier one, no ledge, a hundred holes |
| `viewport_project_test`, three of its cases also at 200 % | The tool, its preview, dashes and marks in each theme, the motor that is deleted, both repairs, saving and opening. Needs a graphics device, no display |
| `closing_test` | The view or the mode deleted while the tool is on |
| `named_features.*` in `tests/core/named_features_test.cpp` | R-SKT-037 TC-2 and TC-3: what a part offers, behind the bar and switched off; a tick and an untick as one step each; refusals and both views |
| `viewport_named_features_test`, two of its cases also at 200 % | R-SKT-037 TC-1 and TC-4: the ways in, rail, beam and nut ticked and undone, the hidden slot outlined, the search, a part with nothing named, a miss; E1 keeps the width of the card after its names change, at 100, 125 and 175 % (#364) |
| `screens_test`, `appearance_test` | SCR-SKETCH-01 while a face is picked, with projected edges, and with lost ones; DLG-SKETCH-04 with eleven features, three ticked, and empty (`screens/sketch_from_part.cpp`) |

## Known limits

- **Tested on blocks.** Since #29 an extrude makes any region of a sketch, so round holes come from the app; the tests of this page still use blocks, and pipes and divided edges bodies that the tests make.
- **Under the pointer.** The model's own edge lies beneath the projected one. While the pointer is on it or on its face, its highlight fills the gaps between the dashes; the mark of the link stays.
- **In a narrow window at 200 %** the hint about lost edges is cut at its end, with "…".
- **No library parts.** C1 of R-SKT-037 waits for the library: only parts made in the project have named features.
- **No picking in the tree.** I1 of DLG-SKETCH-04 also takes a part from the model tree; for now the part is clicked in the view or chosen in E1.
- **Edges by name only.** An edge of a feature that has no name of its own is left out without a word; only when none has one is the tick refused.
