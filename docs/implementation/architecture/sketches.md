---
title: Sketches on planes and faces
---

# Sketches on planes and faces

How a sketch gets its place, how it keeps it when the model changes, and how it is opened. It keeps a sketch as M-SKT-1, realizes part of A-DOC-1, A-KERN-1 and A-NAME-1, implements
R-SKT-005, R-SKT-006, R-SKT-007, R-SKT-051, R-SKT-054, R-SKT-055, R-SKT-056 and R-SKT-057, and builds DLG-SKETCH-01, DLG-SKETCH-06 and the frame of SCR-SKETCH-01. How shapes get into a sketch is on [Drawing in a sketch](sketch-drawing.md), how they are solved on [Sketch solver](sketch-solver.md), and what holds them on [Rules of a sketch](sketch-rules.md).

## From a click to a sketch

```mermaid
flowchart TD
  start["S, or the tool Sketch<br/><small>whatever is selected</small>"] --> selected{"Is one face selected?"}
  selected -->|yes| ask
  selected -->|"no: the selection is dropped"| pick["The next click picks<br/><small>origin planes around the model, plane buttons</small>"]
  pick -->|"an origin plane, or Top (XY), Front (XZ), Right (YZ)"| add
  pick -->|"a face of the model"| ask["sketch_face<br/><small>view of hc_query</small>"]
  ask -->|flat| add["add_sketch"]
  ask -->|"narrow, turned away, curved"| offer["SketchOfferPopup<br/><small>DLG-SKETCH-01</small>"]
  ask -->|"no name"| why["The hint bar says why"]
  offer -->|"one of its planes"| add
  offer -->|closed| nothing["No sketch"]
  add --> open["The sketch is open<br/><small>SCR-SKETCH-01</small>"]
```

| File | What it does |
|---|---|
| `src/core/attach/attachment.h` | The names of faces, `place_of()` for where a sketch lies, `settle()` after every change |
| `src/core/attach/offers.h` | `offers()`: whether a face can carry a sketch, and what to offer when it should not |
| `src/core/attach/views.h` | The views `sketch` and `sketch_face`; they find the sketch with `sketch_args::find_sketch()` and the clicked face with `clicked_face()` of `attach/body.h` |
| `src/core/kernel/face.h` | `flat_face()` with origin and axes, `tangent_plane()` |
| `src/render/drawing.h` | `Drawing`: lines, arcs and filled shapes on a plane, as a layer of the 3D view; the grid |
| `src/shell/sketch_placement.h` | `SketchPlacement`: [choosing a place](#choosing-a-place) for a new sketch or the open one, the offer, and `Target`/`targetAt()` for what a click lands on |
| `src/shell/plane_buttons.h` | `PlaneButtons`: Top (XY), Front (XZ) and Right (YZ) in the hint bar while a new sketch waits, SCR-SKETCH-01.E15 |
| `src/shell/sketch_mode.h` | `SketchMode`: the open sketch, the camera, and the way out |
| `src/shell/sketch_helpers.h` | `SketchHelpers`: all that the mode keeps in the view, and [the rule](#who-deletes-what) for what joins it |
| `src/shell/sketch_tool.h` | `SketchTool`: what every [family of tools](#families-of-tools) offers to the mode. `SKETCH_STATE_TOOL_OVERRIDES` declares what a family without buttons overrides, as placing a shape and using another sketch (#463) |
| `src/shell/sketch_canvas.h` | `SketchCanvas`: what an open sketch looks like, and `straightOn()` for the camera |
| `src/shell/sketch_axes.h` | `axesOf()` and `SketchAxes`: [the axes](#the-axes) of an open sketch |
| `src/shell/sketch_rulers.h` | `SketchRulers`: [the rulers](#the-rulers) along two edges of the view |
| `src/shell/sketch_origin.h` | `SketchOrigin`: [the ways to set the origin](#the-origin), with DLG-SKETCH-06 |
| `src/shell/sketch_origin_mark.h` | `SketchOriginMark`: the mark, its letter and the cross that stays at the plane's 0,0 |
| `src/shell/sketch_face_tint.h` | `SketchFaceTint`: [the tint of the face](#the-model-behind-an-open-sketch) that the open sketch lies on |
| `src/core/attach/sketch_faces.h` | `faces_of_sketch()` and the view `sketch_faces`: which faces of the shown model those are |
| `src/shell/sketch_bar.h` | The toolbar of the sketch with Finish sketch, and the banner of a lost face |
| `src/shell/sketch_offer.h` | The pop-over with the offers |

The sketch belongs to the active part: the one last chosen in the tree or the timeline, else the last one of the project. With more than one part the hint bar names it. A project
without parts gets one together with the sketch, in the same undo step.

### Choosing a place

`SketchPlacement` asks where a sketch lies, for the tool Sketch (a new one) and for Pick another face (the open one, S7 of SCR-SKETCH-01). It is a [layer of the 3D view](viewport.md#layers) of its own, ranked under `SketchMode`, so the face or plane it lights is drawn below the shapes, and a click that no layer above takes comes to it.

| `SketchMode` asks | `SketchPlacement` does |
|---|---|
| `isPicking()`, `isAttaching()` | Says whether a click is awaited, and whether for the open sketch |
| `begin()`, `end()` | The tool Sketch starts (on the one selected face, or it drops the selection and asks) and ends |
| `pickFace(sketch)` | Asks for another face for the open sketch |
| `stop()` | Asks for nothing more and closes the pop-over, when a sketch is opened or left, and for Esc |
| `hint()`, `describe(attachment)` | The hint while it asks; where a sketch lies, for the properties |
| `removeUnused(sketch)` | Undoes the sketch it made, when nothing was drawn and that was the last step; else deletes it |

| It tells `SketchMode` | Then the mode |
|---|---|
| `placed(sketch, at)` | Opens the sketch it made, with the clicked point in sight |
| `attached()` | Shares the moved sketch with its helpers and takes the keys |
| `changed()` | Tells the window, which reads the hint again |

Sketch can be started whatever is selected (`ANYTHING` in `tool_words.cpp`, as Measure): a body, a step, an edge, a corner or several faces are dropped in `begin()` before it asks, so nothing greys the button after an extrude (R-SKT-051 C1).

While a new sketch waits, `SketchPart` shows `PlaneButtons` in the hint bar after the sentence; the mode hands out its `placement()` for them. A button under the pointer or with the focus (by Tab only) calls `lightPlane()`, which lights that plane as the pointer would; a click or Enter (taken from the window's shortcuts in the button's event filter) calls `choosePlane()`, as a click on the plane does. They hide for Pick another face and once a sketch is open.

The origin planes reach around the model: `render::origin_plane_half(bounds)` is the largest distance of the bodies' bounds from the origin along an axis plus 10 % of their largest extent, never under 50 mm. `targetAt()`, the lit plane and the drawn planes (`View::plane_half`) all use it, so a click beside a board lands on a plane (C5, C6). Without bodies the view's own planes stay 100 mm across.

It writes to the mode's `SketchNote` and shows the offered plane on the mode's `SketchCanvas`. `Target` and `targetAt()`, the face of the model or else the nearest origin plane under a place, are public, so that the next tools that ask for a face use them too.

## What the file says

A sketch keeps what it lies on, never where that is. `attachment` in its settings is one of these:

| `attachment` | The sketch lies on |
|---|---|
| none | The Top plane, as in files from before |
| `{"plane":"front","offset":12}` | An origin plane, or one parallel to it |
| `{"datum":"plane-1"}` | A datum plane of the part or of another one |
| `{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}}` | A flat face |
| the same with `"at":[x,y,z]` | The plane that touches a curved face at this point |

| Plane | Normal | X axis |
|---|---|---|
| Top | Z | X |
| Front | -Y | X |
| Right | X | Y |
| A flat face | Out of the body | Along its longest straight edge, else the project's X, else its Y; the largest component is positive |

On a face the origin is the centroid. On a plane it is the origin of the project, moved along the normal by `offset`.

## The name of the face

The number of a face changes with the shape, so it is never stored. `Body::name_of()` gives its [name](naming.md), such as `extrude-1/line-2/side`, and what it looks like, and `Body::find()` finds it again. Files with
the names of before are translated when they are opened. A face without a name by which it would be found again is refused, with the reason in the hint bar.

## When the face moves or disappears

`Document` calls `attach::settle(before, after)` after every command. It works out the place of each sketch again.

```mermaid
stateDiagram-v2
  [*] --> ok
  ok --> ok: the face moved, the sketch follows
  ok --> lost: the face cannot be found
  lost --> ok: the same face is back, or another was picked
  lost --> lost: stays at lastPlane
```

- **The face is found as it was before the sketch.** `place_of()` and `settle()` look for it on `before_sketch()`, the model with the sketch's part built only up to the sketch,
  as the steps built from the sketch do ([Rebuilding the model](rebuilding.md#steps-keys-and-the-cache)). A later feature that joins a boss to that face or cuts into it moves neither
  the sketch nor what was built from it (#276), and a later step that fails leaves it on its face and not `face lost`: `settle()` and `mark_lost()` look on the same model (#277).
  Before, the place was found on the body at the end of the history: a join moved the drawn sketch by the shift of the face's centroid (4.6 mm in the report of #276), and a failed
  later step left the body without a shape, so the sketch was drawn on the Top plane at the origin and could be marked lost.
- **Any earlier step counts, not only the one in the name.** A face named after `extrude-1` also moves when only `sketch-1` or a cut after the extrude changes. `settled()` therefore asks
  `Changes::reach()` whether the body, up to the sketch, may have changed, as [projected edges](projected-edges.md#following-the-source) do. Until #428 it looked at the named step
  alone: what was kept about the face went out of date, and when the body could not be made the sketch went to the origin.
- **Places and projected lines depend on each other.** A sketch may lie on a body whose outline is projected from another body. `settle()` gives the sketches their places, brings projected
  edges and references in line, and repeats both until nothing changes, at most once more than there are parts.
- **Changed behind the rollback bar:** the model before the command has no such face to remember. The last place then comes from what the attachment keeps about the face.
- **The face moves or changes its size:** the sketch moves with it. Its numbers are relative to its origin and do not change. Because the origin is the centroid, a face that
  grows on one side moves the sketch by half of that.
- **The face disappears**, because its feature, part or datum plane was deleted or a formula leaves no body: the sketch keeps all its geometry and stays where it was. `lastPlane` in its
  settings holds that place, also in the file. The view `sketch` says `face lost`, and the banner offers Pick a new face.
- **The same face returns**, by an undo or another value: the sketch lies on it again and `lastPlane` goes.
- **Never another face without a question.** When the name is gone but one face is clearly [most like it](naming.md#finding-a-part-again), the sketch still stays where it was and is marked. The card DLG-MODEL-01 shows that face and the sketch moves when somebody accepts it. The same face is never taken only because it is in the same place.
- **When a file is opened** and a sketch does not find its face, it is placed where the face was, as the file remembers. That is no change of the project.

Pick a new face sends `attach_sketch`, one undo step. It accepts any flat face, whatever its size, and any plane. It refuses a curved one.

A sketch on a face of a later feature, or a body made from a sketch that lies on that body, cannot arise yet, because no feature uses a sketch. Issue 29 has to refuse the second.

## Faces that should not carry a sketch

`offers()` sorts a face by its narrow side and by the angle to the viewer, and gives the offers in their order.

| Fit | When | Offers |
|---|---|---|
| `flat` | None of the others | None; the sketch is made |
| `narrow` | Less than 3 mm, or on a project body less than an eighth of the longer side | Top, Front and Right through the clicked point, the one that faces the viewer most first; Use this face anyway |
| `turned_away` | More than 80° from the direction to the viewer | The same |
| `curved` | Not flat | Tangent plane here, Projected sketch |

A projected sketch lies on the tangent plane and also stores the curved face, as `onto`. Nothing wraps it onto that face yet.

## The open sketch

`SketchMode` is the lowest [layer of the 3D view](viewport.md#layers) but `SketchPlacement`; `SketchPicks`, `SketchMarks` with `SketchConstrain`, `SketchTools`, `SketchEdits` and `SketchProject` lie above it. Each is asked by the view itself.
`SketchMode::share()` says which of them are shown: none while a place is picked, and only the one on top while it has a tool on, as `SketchEdits` has while T is held.

- **Camera.** It turns until the plane is seen straight on, also from a [tilted](viewport.md#free-rotation) view, with the clicked place in sight. Afterwards the former view comes back, with its tilt.
  Meanwhile zoom, pan, orbit, the view cube and the axis widget work as always. With reduced motion it cuts.
- **Drawing.** The grid, the mark of the origin and the shapes lie on the plane. The origin and the shapes show through the model, the grid does not. Widths follow the [interface scale](window.md#interface-scale), positions of the mouse do not.
- **Tools.** The sketch has its own toolbar. The tools of the model are held with `ToolRegister::hold(why)`: disabled, and each says "Finish the sketch first". The tools that work are on [Drawing in a sketch](sketch-drawing.md), [Changing a sketch](sketch-editing.md) and [Projected edges](projected-edges.md); the others are disabled and say that they come later.
- **Ways out.** Finish sketch, another workspace, and Enter or Esc when there is [nothing else for them to end](sketch-drawing.md#in-the-middle-of-a-shape). Another project ends it too. Each finished shape is already in the document, so leaving loses none of them. A sketch in which nothing was drawn goes away again: by an undo when making it was the last step, else with `delete_feature`.
- **Ways in.** A double click on a sketch in the model tree or the timeline, or Enter there. Both mark the open one.
- **The bodies, hidden or shown** (R-SKT-048, SCR-SKETCH-01.E13). `BodiesButton` (`bodies_button.h`), a 24 × 24 px icon button at 100 %, is the last
  widget of the hint bar; `SketchPart` makes it and shows it only while a sketch is open. A click stores `Settings::setShowsBodiesInSketch()`, a choice of
  the member (key `sketchBodies`, shown by default), and `bodiesInSketchChanged` sets the button and the view. `SketchPart::showBodies()` then calls
  `Viewport::setShowsBodies()`: off only while a sketch is open, the choice is off, and none of Project, From part, Pick a new source (`relink`) or the
  picking of a new face for a lost face (`SketchMode::isPicking()`) is on; it runs again after every change of the mode (`refresh()`). Hiding drops
  only what the view shows: the project still rebuilds and the view still keeps the bodies, so the camera, the tool, the selection and the links stay.
  Its tooltip shows also when Tab reaches it, posted after the key is let go, as `ViewRow` does. On is framed and filled with the highlight colour, off
  has neither, also under the pointer.

Undo works while a sketch is open. When the sketch itself is undone, the mode ends.

### The model behind an open sketch

While a sketch is open the model is a background (R-SKT-057, SCR-SKETCH-01.I23). `SketchMode::coversModel()` is true for an open sketch, except while a place is picked.
Then `Viewport::hoverAt()` looks for nothing in the model, so nothing lights up and a click finds nothing to select, and a box goes to `SketchPicks::box()` and never to the bodies.
Before, only a tool of the sketch cleared what was lit, and with no tool on a click went through to the model and selected the face behind the sketch.

- **A box** selects shapes of the sketch: drawn to the right those that lie in it as a whole, drawn to the left also those that it crosses. With none in it the selection is emptied. While a tool is on it selects nothing.
- **Tools that take from the model** (Project, From part, Pick a new source) and Measure look into the model themselves with `Scene::pick()` and light what they would take in their own `draw()`, which runs after that of `SketchMode`. Nothing has to be switched back when they end.

**The tint.** `SketchFaceTint`, a member of `SketchHelpers`, fills the face that the sketch lies on in `ViewColours::plane` at 12 %, with a border of 1 px in `planeEdge` (SCR-SKETCH-01.E20).
`SketchMode::draw()` adds it first, so everything of the sketch lies over it.

```mermaid
flowchart LR
  change["The bodies, the sketch or the shown step changed"] --> ask["The next picture asks sketch_faces"]
  ask -->|"the core is busy"| keep["The last tint stays; the picture after asks again"]
  ask -->|"numbers of faces per body"| make["Drawing::face() copies them<br/><small>from the meshes in the view, cut as the section view</small>"]
  make --> layer["One layer under the sketch"]
```

`faces_of_sketch()` finds the face as it was before the sketch, as [the place](#when-the-face-moves-or-disappears) is found, and then every flat face of the shown model that is left of it: a later step may have divided it, also between bodies.
With `before` it answers for the model as it was before a step, which `FinalResult::showStep()` passes on when the view shows At this step. The answer is empty on a plane, on a tangent plane and for a lost face; while the bodies are hidden nothing is drawn.
The lines of the grid in high contrast are #707070, because the tinted face has nearly the grey they had before (#4a4a4a).

### The axes

While a sketch is open its zero lines are in the view (SCR-SKETCH-01.E19, R-SKT-054). `axesOf(plane)` says which: the sketch's own x and y through its
origin, then each X, Y or Z line of the project's origin that lies in the plane and on neither of them. An own axis on a line of the project's origin has that
line's `colour`; any other x is red and y green.

| Plane | x | y |
|---|---|---|
| Top | X, red | Y, green |
| Front | X, red | Z, blue |
| Right | Y, green | Z, blue |
| A face beside the origin | red | green |

`SketchAxes::draw()` adds at most one layer per colour, 1.5 wide at 70 %, called by `SketchCanvas::draw()` after the region fills and before the origin mark
and the shapes. The lines have no end: `render::part_in_view()` cuts each to a little more than the camera sees, and they are made again when the camera, the
size of the view or the plane changes. A line that the view cannot show is left out. They are helpers only: nothing snaps to them and no click finds them.

`SketchAxis::colour` is an index into `ViewColours::axes` and stands for the letter too, so what names the axes elsewhere asks `axesOf()` rather than
looking at the plane again. A plane with another origin gives the axes through that point, and the project's own lines beside them.

### The rulers

Along the bottom and the left edge of the view the grid lines carry their coordinate (SCR-SKETCH-01.E17, R-SKT-055). `SketchCanvas::draw()` calls
`SketchRulers::draw(view, colours, project, place, step, origin)` for every picture, right after the axes, with the step the grid has at this zoom. So the
rulers are always those of the picture they are in. `labels()` tells what the last picture has; the tests read it.

- **When.** Only while the view looks straight at the plane, in perspective too. Each edge asks which axis has its lines standing on it, so a view turned by a
  quarter or from the other side is right as well. At any other angle the lines do not meet the edges squarely, and there are no rulers.
- **Which lines.** Every n-th from the origin, n the smallest of 1, 2, 5, 10, 20, 50 and 100 with labelled lines 48 px apart and 12 px more than the widest label.
  A smaller n comes back only at 56 px and 20 px more, so nothing flickers. When the grid takes another step, n is chosen anew. An n whose values the
  units would round (`Project::Length::rounded`) is passed over, as two lines could then say the same.
- **At the ends.** A label that has no room at its line is left out with its tick. The one of the origin moves in from the end instead, and what it would touch
  gives way: zero is always found while its line is in view.
- **What is written.** `Project::show()` without the unit, with a real minus sign, 11 px high at 100 %, on a plate of the canvas colour at 90 %, since each text
  lies on its own line. The names at the far ends are bold: X, Y or Z where `axesOf()` says that the axis is the project's own line, else x and y.
- **How it is drawn.** Texts and ticks are pictures (`render::Label`), kept by their text until the look or the scale changes. `Label::under` puts them over the
  grid and the model and under the shapes: it is the number of the first layer that is drawn over the label. They are no widgets, so no click meets them.

The checkbox "From the centre" (E12) stands beside the left ruler, not on it. The origin that `draw()` takes is a point of the plane, by default its 0,0; the
grid is drawn from the same point.

### The origin

What a sketch counts from is the 0,0 of its plane until the member sets another point (R-SKT-056, SCR-SKETCH-01.E18 and S13). It is `Sketch::origin` in the
core: a point in mm in the plane's axes, absent while none is set, so files from before need no change. It is part of the sketch and so of undo, saving and
rebuilding; on a face it moves with the sketch.

```mermaid
flowchart LR
  menu["Right-click: SketchConstrain::menuOpens"] --> ways["SketchOrigin::addTo"]
  ways -->|Set origin here| command["set_origin"]
  ways -->|"Set origin…"| dialog["DLG-SKETCH-06"] --> command
  ways -->|Reset origin| command
  command --> origin["Sketch::origin"]
  origin --> view["view sketch: origin"] --> state["SketchState::originAt(), counted()"]
  state --> drawn["Grid, axes, rulers, mark"]
  origin -->|when a rule is made| from["Constraint::from"]
```

- **The command.** `set_origin` takes `feature` and `x` and `y`, numbers or formulas; without both it is the plane's 0,0 again. It changes nothing else, and refuses the point
  where the origin is already. A formula is worked out once: the origin does not follow the parameter later.
- **Inside the shell all coordinates stay those of the plane.** Only what shows a number or a line that counts asks: `SketchState::originAt()` is the point, `counted()` the plane
  with that point as its origin. The grid and `axesOf()` take `counted()`; the rulers take the plane and the point, so their names stay those of the plane.
- **Rules keep their point.** `count_from_origin()` writes the origin into `Constraint::from` when a distance from it or a lock is made; `base_of()` reads it, and the solver, the
  labels and the words use that. So a later origin changes neither a value nor a shape. The rule list says "from the origin" while the two are the same, else "from the plane's 0,0" or
  "from where the origin was".
- **What does not follow it:** where the sketch lies in the model, the axes *Sketch x* and *Sketch y* of Revolve, and the arrows of a selected sketch.
- **The menu.** *Set origin here* takes the point of a shape, else the crossing of the grid as drawn that is nearest (`SketchCanvas::crossingNear()`). It is disabled with its reason
  where the origin is, and while the plane is seen from the side. A line or a curve has no entry.
- **The dialog** closes on Esc, on a click elsewhere, and when the origin or the sketch changes from elsewhere (`setSketch()`); then nothing changes. A field that nobody touched sends the
  exact number and not the rounded text. A formula shows its result below the field, so the dialog grows and moves up when it would leave the screen.
- **The mark** is 5 px in radius with arms of 10 px at 100 %. The letter O stands at its lower right: at the lower left is the badge of a rectangle's corner, the most
  common place for an origin.


### Families of tools

The tools of an open sketch come in five families: `SketchEdits` (Offset, Trim, Fillet, Mirror), `SketchTools` (the shapes), `SketchDimension`, `SketchProject` and `SketchFromPart` (Project ▸ From part).
Each implements `SketchTool`, and `SketchMode` knows them only through it and the list `SketchHelpers::tools()`, in this order:

| Order | Family | Takes the selection | On top |
|---|---|---|---|
| 1 | `SketchEdits` | Yes, the whole shapes in the order of the sketch | Yes: Trim with T held hides the others |
| 2 | `SketchTools` | No | No |
| 3 | `SketchDimension` | Yes, shapes and points; the sizes can still be changed until something is clicked | No |
| 4 | `SketchProject` | It lets go of it | No; Enter does what Esc does |
| 5 | `SketchFromPart` | It lets go of it | No; Enter and Esc end it, as Done does |

- **Which tool.** The first family with a tool on names the tool and the hint. Only one is on at a time, except Trim held over a tool that draws, which comes first.
- **A tool is picked.** `SketchMode::useTool()` asks `familyOf()` for the one that `has()` it and switches the others off, from the last to the first. When that family takes the selection, the mode collects it, clears the picks and gives it to `use()`.
- **Esc and Enter** go to each family in turn, until one takes them (I2 of SCR-SKETCH-01): the order decides what they do. Enter goes to the conflict card first, and `SketchDimension::enter()` finishes the field on a label even while its tool is off, so it comes after the families that draw.
- **The sketch.** Opening, reading and leaving give every family the sketch, or none, in the order of the list.

A new family is a class that derives from `SketchToolObject` (a `SketchTool` that is a QObject and declares the signals `changed()` and `said()`); a member of `SketchHelpers` below what it uses, and one line `add()` in its constructor, in the place of the order that Esc and Enter need; its buttons in `sketch_bar.cpp`; and its files in `CMakeLists.txt`.
`SketchMode` does not change: `tests/shell/viewport_family_test.cpp` adds a family that the mode does not know, and its tool is switched on and off, named, hinted, given the selection, Esc, Enter and the sketch.
Before, `sketch_mode.cpp` named the families on 58 lines, in the constructor and eleven functions: `tool()`, `hint()`, `useTool()`, `enter()`, `escape()`, `share()`, `shareKeys()`, `open()`, `read()`, `leave()` and `pickFace()`. It still names two of them on 4 lines, for what only they do: a projected edge gets a new source or loses its link, an outline that crosses itself is shown only while no shape is begun, and T works only while no shape is being drawn.

### Who deletes what

**The rule: whatever refers to the view, or to something in it, is a member of `SketchHelpers`, below everything that it refers to itself.** C++ deletes members from the last to the first, so no helper
outlives what it uses, and none has to ask whether that is still there. `SketchHelpers` goes as one piece: with the mode, or with the view (`Viewport::keep()`), whichever is deleted first.

| Member, from the first to the last | Refers to |
|---|---|
| `SketchValues` | The project, the view; its fields are widgets in the view |
| `SketchTools` | The project, the view, `SketchValues`; its option is a widget in the view, which it deletes |
| `SketchPicks` | The project, the view |
| `SketchMarks` | The rules, the view |
| `SketchClash` | The rules, `SketchMarks`, the view; its card is a widget in the view, which it deletes |
| `SketchArrows` | The rules, `SketchPicks`, `SketchMarks`, the view |
| `SketchConstrain` | The project, the rules, `SketchPicks`, the view; its list of rules is a widget in the view, which it deletes |
| `SketchEdits` | The project, the view, `SketchValues` |
| `SketchProject` | The project, the view |
| `SketchFromPart` | The project, the view; its card is a widget in the view, a member of it |
| the action of Enter | The view |

- **Choosing a place.** `SketchPlacement` is a child of the helpers, not a member, as it refers to the mode's note and canvas, which stay with the mode; it goes after the helpers' members, with the helpers. It deletes its pop-over.
- **The view goes first.** `~Viewport()` deletes the helpers before anything of its own. The mode then has no sketch open and no helpers, says nothing, and opens nothing any more: `open()` and the tool Sketch do nothing.
- **The mode goes first.** `~SketchMode()` deletes `SketchPlacement` with its pop-over, then the helpers, so nothing of the sketch is left in the view. The helpers go before `SketchRules`, which refers to the project only and stays with the mode. What the rules tell the view ends with the helpers.
- **The tools.** `ToolRegister::build()` is told who owns the functions it keeps, here the helpers, and drops them when the owner is deleted. It tells nobody, because its listeners may be half deleted themselves.
- **The window.** The modes go before the tree, the timeline and the view: see [Modes](window.md#modes).

## Tests

| Test | What it checks |
|---|---|
| `attachment.*` in `tests/core/attach_test.cpp` | Origin, normal and axes; other parts; names; following, losing and finding a face; saving; refusals (R-SKT-005, R-SKT-006) |
| `attach_earlier.*` in `tests/core/attach_earlier_test.cpp` | R-SKT-006 TC-8, R-SKT-026 TC-9 and R-SKT-041 TC-8: a face moved or taken away by a step before the one it is named after, also behind the rollback bar, across parts and through projected edges (#428) |
| `sketch_offers.*`, `sketch_views.*` | Narrow, turned away and curved faces, the order of the offers (R-SKT-007) |
| `tests/render/drawing_test.cpp` | Lines, arcs and the grid on a plane, and the part of an endless line in the view |
| `viewport_bodies_test` | R-SKT-048 TC-1 to TC-5: the bodies switch, its place, look and tooltips by pointer and Tab, the view without bodies, the model rebuilt behind it, Project and From part, and the choice of two members; TC-1 and TC-2 a second time at 200 % as `shell.viewport_bodies_test_at_200_percent`. Needs a graphics device, no display |
| `viewport_sketch_axes_test` | R-SKT-054 TC-1 to TC-3: the axes on the three planes and a face, their colour, width, order and ends, at 100 and 200 %, bodies shown and hidden, Project and From part, no planes; `axesOf()` alone; turned, near and far views; the picture in every theme. Again at 200 % of the screen as `shell.viewport_sketch_axes_test_at_200_percent`. Needs a graphics device, no display |
| `sketch_origin.*` in `tests/core/sketch_origin_test.cpp` | R-SKT-056 TC-1, TC-3 and TC-4: the default on three planes and a face, set and reset, shapes and rules unchanged, distances and locks from it, rebuild, saving, undo |
| `viewport_sketch_origin_test`, partly also at 200 % | R-SKT-056 TC-2, TC-3 and TC-5: the menu, the dialog with refusals, formulas and a new name, the mark, what counts from it and what does not, a dimension to it, wide letters |
| `sketch_faces.*` in `tests/core/attach_test.cpp` | R-SKT-057 C6 and C7: which faces the view names, also divided ones, before a step, on planes and when lost |
| `viewport_sketch_cover_test` | R-SKT-057 TC-1 to TC-3: hover, clicks, boxes and Delete beside the sketch, Project and Pick a new source, the tint and the colours over it in three looks. Needs a graphics device, no display |
| `viewport_sketch_test` | Picking, the pop-over, the banner, a tilted view, held tools, the lists, undo, all in the window. Needs a graphics device, no display |
| `closing_test` | The view, the sketch mode and the window deleted in either order, in the middle of something; no helper left over, with a key and a mouse event to each; a call that still waits in the queue. Best run with the address sanitizer |
| `screens_test`, `appearance_test` | SCR-SKETCH-01 empty, with shapes and with a lost face, DLG-SKETCH-01 flat and curved, at every [scale](window.md#interface-scale) and in every theme |

## Known limits

- **R-SKT-056, axis names:** on Front or Right with a local origin, the rulers keep the names of the plane's axes, although the lines through the origin are no longer the project's own.
- **The origin is not linked** to the corner it was set on, nor to a parameter: when that corner is moved, the origin stays.
- **R-SKT-005.C1:** library parts cannot be inserted yet, so no sketch lies on one. Datum planes have the command `add_plane` and no control in the window.
- **R-SKT-007, curved faces:** no command makes one yet. The core's tests use cylinders, and the pop-over is tested with made answers.
- **SCR-SKETCH-01:** the count of what is free comes with issue 18.
- **R-SKT-015.C8:** C is Circle in a sketch and [Chamfer](rounds.md) outside.
- A finished sketch is not drawn in the model, only named in the tree and the timeline.
- **Rulers in inch fractions:** the lines are labelled in steps of 1, 2, 5, 10 …, so with a grid of 1/4 in the labels can be 1 1/4 in apart.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The entity that a sketch is (audit, #402) |
| 2 | 2027-01-02 | `sketch_tool.h`: one declaration of the overrides of a family that is a state; nothing visible changed (refactor, #463) |
