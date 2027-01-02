---
title: 3D view
---

# 3D view

How the model gets onto the screen, how the camera moves and how something is selected. It realizes A-REND-1 and part of A-UI-1
as far as they are built, and implements R-VIEW-001 to R-VIEW-004, R-VIEW-013, R-VIEW-014, R-VIEW-015, R-VIEW-017 and R-VIEW-018. The cut through the model (R-VIEW-006) is on [The section view](section-view.md).

On 14 December 2026 every test of the 3D view passed on GitHub's Mac, Windows and Linux computers (run 49374607812) and on a Mac here.
GitHub's Windows and Linux computers have no graphics hardware and draw with the processor: 500,000 triangles take 144 ms a picture on
Windows and about 300 ms on Linux. Windows and Linux with graphics hardware have not been tried yet. The last run for issues 1 to 9 and 145, 49416743667, passed on all three.

## Who does what

```mermaid
flowchart TD
  core["hackcad_core"] -->|"events, hc_fetch_mesh"| project["Project<br/><small>bodiesChanged()</small>"]
  project --> viewport["Viewport<br/><small>SCR-SHELL-02.E7</small>"]
  viewport --> scene["render::Scene<br/><small>bodies, search</small>"]
  viewport --> camera["render::Camera"]
  viewport <--> selection["Selection<br/><small>one per project</small>"]
  viewport -->|"scene, view"| renderer["render::Renderer<br/><small>the only code that knows Dawn</small>"]
  renderer -->|"window"| screen["Metal, Direct3D 12, Vulkan"]
  renderer -->|"picture"| image["Image<br/><small>tests, Wayland</small>"]
```

| File | What it does |
|---|---|
| `src/render/camera.h` | `Camera`: where the model is seen from; orbit, pan, zoom, fit, the standard views, free rotation and the way back to upright |
| `src/shell/camera_turn.h` | `CameraTurn`: the animated jumps, and an orbit that stands a tilted model up first |
| `src/shell/step_framing.h` | `StepFraming`: [brings a chosen step into view](#bringing-a-chosen-step-into-view) (R-VIEW-017), and on demand with View ▸ Bring into view (R-VIEW-018); `framedCamera()`: where the camera goes for an area |
| `src/render/scene.h`, `scene.cpp` | `Scene` and `Body`. `scene.cpp`: what the scene holds, its box, its cut, the nearest face along a ray, `chain()` for tangent edges |
| `src/render/scene_body.cpp` | `Body`: the copy of a mesh and the tree of boxes around its triangles |
| `src/render/scene_pick.cpp` | `pick()`, `pick_all()` and `inside()` for boxes |
| `src/render/scene_inside.h` | The arithmetic of boxes, rays and triangles that these share |
| `src/render/renderer.h`, `shaders.h` | `Renderer`: draws a scene into a window or a picture |
| `src/render/renderer.cpp`, `renderer_pen.cpp`, `renderer_inside.h` | The device, the surface and the pipelines; one picture is a sequence of named steps (canvas, view and paint tables, marked items, flat shapes, the render pass whose faces, edges, dots and flats are drawn by `Inside::Pen`) |
| `src/render/render_support.h`, `.cpp` | What is worked out on the processor, with no WebGPU: view and paint tables, marked items, corner dots, flat shapes, the origin planes |
| `src/render/in_front.h` | `find_in_front()`: [which bodies hide something of others](#parts-in-front-of-the-selection) (R-VIEW-008) |
| `src/render/vec.h` | `Vec2` and `Vec3`: points and directions in millimetres or pixels |
| `src/render/drawing.h` | `Plane` and `Drawing`: lines, dashed lines and filled areas on a plane; the grid of a sketch and of the ground (`grid_step()`, `grid_span()`, `grid_band()`); `part_in_view()`: the part of an endless line that the view can show |
| `src/render/ghosts.h` | `find_ghosts()`: the edges of the top that the model hides from below; `dashes()`: lines cut into dashes |
| `src/shell/viewport.h` | `Viewport`: the widget, its mouse, trackpad and keys, the actions of the View menu, the message when there are no graphics |
| `src/shell/viewport_input.cpp` (it and `viewport.cpp` take the renderer names from `viewport_names` of `viewport.h`) | The pointer, hover, drag and wheel members of `Viewport` (`startDrag()`, the left, middle and wheel gestures [below](#scrolling-and-dragging)), with the helpers only they use; `viewport.cpp` keeps the rest and `viewport.h` is one header for both |
| `src/shell/view_layer.h` | `ViewLayer` and `ViewLayers`: what works in the view on top of the camera, [in which order](#layers). `VIEW_LAYER_DRAG_OVERRIDES` (draw, hover, press, move, release) and `VIEW_LAYER_KEY_OVERRIDES` (draw, hover, press, release, key) declare what such layers override (#463) |
| `src/shell/ground_grid.h` | `GroundGrid`: [the grid on the ground plane](#the-ground-grid), SCR-SHELL-06.E12 and E13 (R-VIEW-016) |
| `src/shell/bottom_view.h` | `BottomView`: the label, the marks and the ghosts of the [view from below](#the-view-from-below), SCR-SHELL-06.E4, E5 and S1 |
| `src/shell/camera_keys.h` | What scrolling and a middle drag do by the keys held; the only place that says so. Settings takes its names of the keys from here too |
| `src/shell/view_corner.h` | `ViewCorner`: the place in the corner, which of the two widgets is in it, and the row of buttons under it |
| `src/shell/view_row.h` | `ViewRow`: the five icon buttons under the widget, their place, look, names and tooltips, SCR-SHELL-06.E11; `ViewButton`: one of them |
| `src/shell/view_pictures.h` | The pictures on the buttons: the cube, the hand, the turning arrows, the two floor grids of the projection button and the four boxes of the display button |
| `src/shell/display_mode.h` | `DisplayMode`: [the four displays](#the-four-displays), their menu on the button and in View ▸ Display, and which one each workspace has; SCR-SHELL-06.E3 (R-VIEW-007) |
| `src/shell/see_through.h` | `SeeThrough`: [the parts in front of the selection](#parts-in-front-of-the-selection) and the line about them in the status block, SCR-SHELL-08.E5 (R-VIEW-008) |
| `src/shell/view_cube.h` | `ViewCube`, SCR-SHELL-06.E1 |
| `src/shell/axis_widget.h` | `AxisWidget`: the ring with the balls, SCR-SHELL-06.E7 |
| `src/shell/bodies_button.h` | `BodiesButton`: the switch that hides the bodies in an open sketch, SCR-SKETCH-01.E13 |
| `src/shell/sketch_in_place.h` | `SketchInPlace`: [a selected sketch drawn where it lies](#a-selected-sketch), SCR-MODEL-01.E7, S5 and I4 (R-SKT-047) |
| `src/shell/status_block.h` | `StatusBlock`: [the pill in the lower-right corner](status-block.md) and its list, SCR-SHELL-08 |
| `src/shell/section_mode.h` | `SectionMode`: [the section view](section-view.md), SCR-SHELL-07 |
| `src/shell/picture_button.h` | `PictureButton`: a button with a drawn picture beside its words, for "Finish sketch"; `drawEye()`, the eye of the rows that can be hidden |
| `src/shell/view_modes.h` | `ViewModes`: what the buttons Pan and Orbit do, which of them is on, and the pointer for orbiting; SCR-SHELL-06.E9 and E10 |
| `src/shell/selection.h` | `Selection`: what is selected, the same for the view, the tree, the timeline and every workspace |
| `src/shell/native_window.h` | The window handle of a widget, per system |
| `src/shell/split_view.h`, `step_pictures.h` | A second `Viewport` beside the first for the [Split view](history.md#pictures-of-the-steps-and-split-view), and pictures of the steps drawn off-screen by a `Renderer` of their own |

A `Viewport` made with `Without::ProjectBodies` shows only what `setBodies()` gives it, not the bodies of the project; the left side of the Split view is one.
`setShowsBodies(false)` leaves the bodies out of the view while a sketch hides them ([the open sketch](sketches.md#the-open-sketch)): `scene()` then
gives an empty scene, and everything that draws, hovers or picks reads `scene()`, so no body is drawn, hovered or picked, and the view from below
has no ghosts. The bodies stay in the view meanwhile, for the selection, the middle of the model, fitting and the origin planes, and come back at once.
`cameraChanged()` is sent whenever the camera moves, also during an animated turn, so that a second view can follow it.

Three libraries keep this apart. `hackcad_scene` has neither Qt nor Dawn, so the memory checks test it with the core's tests.
`hackcad_renderer` has Dawn, privately, and no Qt. `hackcad_shell` has Qt.

## What A-REND-1 and A-UI-1 say, and what is built

The functions of A-REND-1 are `Renderer::start(window)` and `draw(scene, view)` (P1), `Scene::pick(camera, size, point)` (P4) and `Renderer::picture(scene, view)` (P5).
The scene (P2) holds bodies with the hovered and selected items, the origin planes, layers, the ghosts of the view from below and the plane of the [section view](section-view.md). The ghost of a model tool (#31) is two layers of the view: its faces in the theme's `ghost` colour at 30 %, and its
edges as dashes over the model (`ghostFailed`, red, when the step cannot be built); see [Extrude, Revolve, Sweep and Loft](model-tools.md). The view also says which of [four displays](#the-four-displays) is used and which bodies are
[in front of the selection](#parts-in-front-of-the-selection). Toolpaths and height fields are not built. The camera (P3) orbits, pans, zooms, turns like a trackball and tilts, has the standard views and both projections; two views link their cameras only in the Split view, where each follows the other's `cameraChanged()`.
`picture()` serves the tests, a window without a display and the pictures of the steps in the [history](history.md); thumbnails of project files are not built. In the shell (A-UI-1 P5) the corner,
its row of buttons, the keys and gestures and the selection by click and box are on this page.

## Drawing

- **Faces** have one colour and are shaded by the direction they face, so three sides of a box differ.
- **Edges** are strips as wide as the line, in pixels of the screen. WebGPU's own lines are one pixel wide.
- The picture is smoothed with four samples per pixel. The depth runs from 1 near to 0 far, which keeps far things exact.
- Lines are as many times thicker as the [interface scale](window.md#interface-scale) says, and the picture still has every pixel of the screen, so they stay sharp.
- Colours come from `viewColours()` in `theme.h`. Tests measure their contrast (UXR-SHELL-002.C3).
- `View::colours` gives single bodies a colour of their own, such as that of a STEP file. With an alpha below 1 a body is see-through and is drawn after the solid ones, so what lies behind a [reference](import.md#references) stays visible.
- A project without bodies shows the three origin planes, 100 mm wide, in grey, but not while a sketch is open (`SketchMode::draw()`, R-SKT-054 C4). While [Sketch](sketches.md) asks for a place they are shown in every project, reaching 10 % of the model beyond it on every side (`View::plane_half` from `render::origin_plane_half()`; `origin_planes(half)` keeps the last mesh), and the one under the pointer or a plane button lights up.
- A body can be placed many times: a `render::Placed` in the scene names a body and where it stands, and all places share its mesh on the graphics card. In the workspace Assembly the view has its own scene (`Viewport::setOwnScene()`), beside the stand-in of a preview. See [Placed parts and sub-assemblies](assembly.md).
- A `Layer` is a body that is not part of the model, such as the grid and the shapes of an open sketch: not found by `pick()`, with its own colour and width, and on top of
  everything if it has to be. `drawing.h` makes them. A picture has at most 32 (`render::LAYERS`).

### Window or picture

With Qt's platforms `cocoa`, `windows` and `xcb` the renderer draws into the widget's own window. A widget with its own window lies over
everything that Qt paints, therefore:

- The corner, which is the view cube or the axis widget with the buttons under it, and the selection box are drawn by the renderer; the corner as a picture that Qt made, with the mark of what has the focus. Only so can the model be seen between and behind the buttons.
- The outline of the selection box lies on whole pixels. Between two it would have half its colour on both.
- The fields and the option of the [drawing tools](sketch-drawing.md), the banner of a [sketch that lost its face](sketches.md) and the message have windows of their own, and so has a side panel that [opens over the view](window.md). Any other control over the view needs the same.
- `main.cpp` sets `AA_DontCreateNativeWidgetSiblings`, without which every other widget of the window would get one too.

On other platforms, which means Wayland and tests without a display, the renderer makes a picture and the widget paints it.

### When the device is lost or missing

The next picture starts a lost device again, and `on_lost()` asks for that picture at once. Nothing is fetched from the core again,
because the scene keeps the meshes. Without any device the view shows SCR-SHELL-02.S8; the document does not depend on it.

### Shaders on Windows

Direct3D needs the shaders translated once more. Dawn's own choice for that is `dxcompiler.dll`, and it gives no device when the file is
missing. The renderer switches that off (`use_dxc`), so Dawn uses `d3dcompiler_47.dll`, the compiler that is part of Windows.

Dawn does not find that file by itself: it looks beside its own library and the program, and then asks for the bare name in a way that
Windows refuses with error 87. `start()` therefore gives Dawn the system folder, as Windows names it, as the first place to look
(`additionalRuntimeSearchPaths`). Our shaders need no shader model above the 5.1 of this compiler.

## Camera

The camera has a centre, two angles, a tilt and a height. The second angle stops at straight up and down, so upright edges stay upright.
The tilt is how far the camera is rolled about its view direction. It is 0 except after a drag on the axis widget, and with 0 everything is
computed as before there was a tilt.
Orthographic and perspective show the plane through the centre at the same size.

An orbit turns around what is under the pointer, or the centre of the model, and a pan keeps the same point under the pointer. `pivotAt()` finds it: a
face, else just beside the model the edge or corner that `pick()` would light, at its depth, else the centre. Without the second step, a press a
fraction of a pixel beside an edge moved the model about a tenth less or more than the pointer, because the centre is farther away than the edge.

`setNavigation()` chooses between SketchUp's and Fusion's
buttons, as page Navigation of the [settings](units-and-types.md) says. A jump takes 200 ms, and none when the system asks for less motion and Qt is 6.12 or newer.

Each workspace has its own camera: `place()` and `setPlace()` keep and restore it.

### Bringing a chosen step into view

When steps become the chosen ones, the view moves so that what they drew or changed is in its middle (R-VIEW-017). `Timeline` and `ModelTree`
both send `stepsChosen(part, steps)`: a click or the arrow keys in the history bar, Roll back to here, Roll to end, the rollback bar dropped after a
step, and rows selected in the model tree. `StepViews` passes it to its `StepFraming`, one per window.

- **When.** A choice that rolls back starts a rebuild. `bring()` then waits for `Project::bodiesChanged`, so the area is taken from the shape that
  the next picture shows (C8); otherwise it waits for the steps' shapes, or moves at once. The first choice also ends the whole-model fit that a new
  or opened project starts with (R-VIEW-002 C9), as a move by the member does.
- **The area.** `areaOf()` reads the view `step_shapes` that the step pictures read: a sketch's curves, as the sketch is drawn in place; the faces
  a feature changed on the bodies after it, which for a join are faces of the body it joined; several steps together, their union. Where that gives
  no point (a failed, suppressed or unbuilt step, a sketch without curves, a part's row, Roll to end) it is the eight corners of the box around the
  part's bodies as shown.
- **Where the camera goes.** `framedCamera()` returns nothing when the rectangle of the projected points has its centre within 15 % of the width and
  height of the view's middle and lies inside the view less a margin of 7.5 % of its smaller side (C4). Otherwise it pans the rectangle's centre to the
  middle and backs off, never in, until the rectangle fits with that margin, repeating both because in perspective each changes the other (C5, C6).
  The direction, tilt and projection stay.
- **The move.** `Viewport::goTo()` is the eased 200 ms jump of the standard views, and at once with less motion. A drag, scroll or key of the member
  stops it where it is. Hovering a step and a click that only changes the left side of the Split view send nothing (C10).
- **Turned off** (R-VIEW-018 C3 to C5). `Settings::bringsStepIntoView()`, the member's `stepIntoView`, checked at first, is the checkbox "Bring a
  chosen step into view" on the Navigation page of Settings, under "Mouse and trackpad". Unchecked, `bring()` still ends the whole-model fit and
  then does nothing; the selection changes as before.
- **On demand** (R-VIEW-018 C1). `StepFraming` owns the action View ▸ "Bring into view", Shift+F, which `Viewport::addViewAction()` adds to the
  view's actions; the View menu puts it right after "Zoom to fit". The chosen steps are the selected body items whose id is a step of one part
  (`chosenSteps()`); with them it waits for a running rebuild as `bring()` does, otherwise it takes the points that Zoom to fit would take, the
  selection's or the whole model's. Either way `framedCamera()` is asked with `evenNearMiddle`, which skips the stay-put test of R-VIEW-017 C4.
- **Zoom to fit** (R-VIEW-018 C2). `Viewport::setFramedPoints()` lets `StepFraming` give the points that Zoom to fit frames: the chosen steps'
  area, else nothing, and then `pointsToFit()` as before. A step that joined into an earlier body now keeps its selection item across a rebuild
  as a sketch does (before, its body item was dropped because no body of that name is shown), so Shift+F and Zoom to fit still see it chosen.

### Free rotation

Only the axis widget tilts the view (R-VIEW-014). `Camera::roll_ball()` turns the model like a ball as large as the ring: a drag across the ring is
180°, and a drag along it tilts the horizon. `rotate()` turns the three directions of the camera and then reads the angles and the tilt from
them, so nothing stops or jumps at the poles.

Straight above and below the model a tilt and an orbit about the vertical are the same movement. There the turn is put into the azimuth, the tilt is 0
and `is_upright()` is true.

`CameraTurn::orbit()` takes every other orbit. With a tilt it turns the model upright in 200 ms, keeps the view direction, and adds what is dragged
meanwhile. At the end what was grabbed is under the pointer again. A pan, a zoom or a press on the corner during that time first arrives at the upright
view. Pan, zoom and "Zoom to fit" keep a tilt; a standard view ends it.

### Scrolling and dragging

| Input | Does |
|---|---|
| Wheel up or down, or two fingers that begin up or down | Zooms at the pointer, 1.2 times per notch |
| Wheel sideways (a tilt wheel, or Shift + wheel on macOS), or two fingers that begin sideways | Pans; a wheel notch moves the picture by a tenth of the view's width, two fingers carry the point under the pointer along in both directions |
| With Option (Alt) | Orbits; a wheel notch turns 15° about the vertical |
| With Control | Pans; a wheel notch moves the picture by a tenth of the view's height |
| Pinch | Zooms at the pointer |
| Left drag | Orbits about the point under the pointer, or the middle of the model over empty space, in both styles |
| Option (Alt) and left drag | Pans in both styles, with Shift too, keeping the point under the pointer under it |
| Shift and left drag | Draws the selection box, which replaces the selection |

`scrollMove()`, `plainScrollMove()` and `middleDragMove()` choose the move. On a Mac Qt calls the Control key `MetaModifier`, because Command is `ControlModifier`.

- **One gesture, one move.** `wheelEvent()` chooses when the fingers begin and keeps the move, and the point it turns around, until the momentum
  has run out. Qt may report an end before the momentum, so an event after an end starts a new gesture only when it is not momentum.
- **Up or sideways.** With no key held, `m_scrollPlain` says the move is still open: the first event that moves chooses with
  `plainScrollMove()`, zoom when it is more up or down than sideways, pan otherwise (a tie pans). Two fingers keep that choice to the end of
  their momentum, so a zoom that drifts sideways does not pan, and a pan follows the fingers up and down too. A wheel chooses again at every notch.
- **Either axis.** macOS turns the wheel sideways while Shift is held, Windows and Linux while Alt is held. With Alt a wheel turns by the axis
  that moved; with no key a sideways notch pans, which is what Shift + wheel does on macOS. A zoom follows the vertical movement only.
- **Left button.** A press is a click until the pointer has moved the drag distance. `m_clickBecomes`, set at the press, says what it is then: an
  orbit, a pan with Option (Alt), which wins over Shift, or the selection box with Shift. `startDrag()` is the one place where any of them begins.
  What takes the press first never gets here: the corner and its buttons, a tool's handle, and in an open sketch a shape, which a drag moves
  (`SketchPicks::press()`). A press on empty space in an open sketch therefore orbits too. The box is provisional (SRC-41): which gesture draws it
  is to be decided again with testers.
- **The hint.** `ModelSelectionMode::hint()` says how the left button works while nothing is selected and no tool is on, once the project has a
  step: "Click to select · Drag turns the view · Option + drag moves it · Shift + drag for a box", with Alt on Windows and Linux.
- **Alt and the menu bar.** `QMenuBar` takes the keyboard when Alt is released, unless the mouse was used meanwhile, and a wheel does not count.
  After scrolling with Alt the view therefore sends itself a mouse move.

### The buttons Pan and Orbit

While one is on, a press with the left button begins a pan or an orbit at once, with the same `startDrag()` as the middle button. There are no
clicks then, so nothing is selected, and `hoverAt()` lights nothing. The cube, the projection, the middle button and scrolling work as before;
Option (Alt) with a left drag pans in both modes.

The viewport owns the mode. `WorkspaceFrame` ends it when a tool starts, the workspace changes or another project opens. Esc ends the mode first, then a
panel over the view, then the tool. The hint bar says so with guided mode off too, because the left button does something unusual.

### The view from below

From straight below, the part is turned over about its X axis: left stays left, and the front is at the top of the picture. `BottomView` then shows
"Bottom (flipped on X)", FRONT and BACK at the edges of the model, and the features of the top as ghosts (R-VIEW-004). `BottomView::isFlipped()` says
when: upright, within 1° of straight below, and with an azimuth within 1° of 0. The azimuth has to be asked too, because [straight below a roll is an
orbit](#free-rotation) and `is_upright()` stays true. It is asked for every picture, so no way out of the view can be forgotten.

| Ghost | Line | What it is |
|---|---|---|
| Pocket | Dashes of 5 with gaps of 4, 0.8 of the colour of an edge | The floor and the rim of what goes into the top |
| Outline | Dots of 1.5 with gaps of 3.5, 0.6 of that colour | What stands on the top, and steps in it |

- **Which edges.** Those beside a face that looks up, where the model hides them from straight below. The rim of a straight through hole is not hidden. Of edges right above
  each other only the lowest is there. A channel across the whole part counts as steps, so it has dots. `find_ghosts()` knows only the meshes.
- **Only to look at.** They are a `Layer`, which `pick()` does not know, and sketches have no hold on them (C5). To line up with a hidden edge, project it
  from the top view; the sketch then snaps to it from below too.
- **In their true place.** In perspective a ghost on the top is therefore a little nearer to the middle than straight above.
- **On a thread of its own.** `BottomView` gives a copy of the scene to a [`LatestJob`](window.md#state-and-threads); the bodies in it never change
  and are shared. A result is taken only when the scene still has the same bodies; otherwise it is thrown away, and a picture that finds the
  bodies changed cancels the search and begins a new one. Between a change and the new result there are no
  ghosts. While the core [rebuilds](rebuilding.md), the old model keeps its ghosts, because it is what is shown.
- **The same length on the screen.** Zooming cuts the known lines into new dashes when they would be a sixth of a doubling off, on that thread too.
- **The texts** are pictures that the renderer draws, so they need no windows of their own. Invisible labels in the same places serve screen readers and
  tests, and the label is announced when it appears. They follow after the picture, never while it is painted.
- **Making way.** `arrange()` looks for a place free of the corner, the card of a sketch and the other texts: for the label top centre, left of the corner,
  then at the bottom, and then the same in two lines; for a mark outside of its edge, inside of it, or as near as the view has room. What finds no place
  is left out. The hint line and the banner are not in the view.

### The view cube and the axis widget

`ViewCorner` shows one of them, as `Settings::cornerWidget()` says; the setting belongs to the member's [profile](units-and-types.md). Both have the same
place, 84 by 84 at 100 %, so the row under them stays under the pointer.

- Each ball is a real button without a picture of its own, named such as "X: Right view", so Tab and a screen reader reach it. The widget draws all
  of them, the nearest last, and `ballAt()` finds them in the same order.
- A press on the widget waits: up to 4 px it is a click, which turns to the view of a ball and does nothing beside one. Farther, it rotates, also when it
  began on a ball. A press in the outer fifth of the ring, off the balls, holds the ring and tilts.
- The red and the green are darker than in the mockup, so that a white letter on them has a contrast of 4.5. In dark colours the balls are light and
  their letters dark.

### The row of buttons

`ViewRow` holds the switch, Pan, Orbit, the projection and the display, in this order, 24 by 24 each at 100 %, 2 px under the widget. It owns everything about them
but what a click does: `ViewCorner` connects the switch, `ViewModes` takes Pan and Orbit, `Viewport` connects the projection, and `DisplayMode` the display.
`Viewport::placeControls()` only puts the corner in the upper right and keeps the view large enough for it.

- **The pointer.** The corner has no window that the system knows, so the view passes on what the pointer does: `hover()`, `press()`, `drag()`,
  `release()`, `cancel()` and `showToolTipAt()`. A press in a gap between two buttons does nothing; it does not select behind them.
- **Seen over the model.** A button has no background until it is pointed at, has the focus or is on. `ViewButton` therefore draws its picture with a
  thin halo in the colour of the view, which keeps the contrast of 3:1 over any face or edge.
- **The projection picture.** A floor grid with four lines each way (`drawFloorGrid()`, `drawFlatGrid()`): narrowing from 14 to 7 px wide in perspective,
  a flat 14 by 10 px grid in orthographic. At 16 px the lines are 1 px thin and lie on the middle of pixels, sideways ones included, so that four lines within
  7 px stay apart; the slanting ones are softer. Its halo is 0.7 px (`GRID_HALO`) instead of 1.3 px, which would fill the gaps between lines.
- **The display picture.** A box as the display draws it: filled, filled with edges, edges alone, or faint with its hidden edges.
- **Tooltips.** Qt places a tooltip by the height of the pointer, which differs between systems, and it covered the row. `showToolTip()` moves it to
  6 px under the row, or above it where the screen ends. Tab shows them too. They go when the row is hidden, a button is clicked or its words change. The projection's are two lines (a break after the first sentence), so that they fit the screen at 200 %.
- **Keys in tooltips.** `setProjectionKey()` takes the key O away from the projection, and out of its tooltip, while a sketch is open, where it belongs to Offset.

A further button needs one `add()` in `ViewRow`, a `setLook()` with its picture, name and tooltip, and what it
does. The row and the smallest size of the view grow by themselves.

Any other control over the view needs a window of its own in `startGraphics()`, to be hidden in `showProblem()`, and an arrow as its pointer.

## The four displays

Shaded, Shaded with edges (the default), Wireframe and X-ray (R-VIEW-007). `render::View::display` carries the choice to the renderer; `DisplayMode` keeps one
for each workspace until another project is opened. Nothing of it is saved, and it changes neither the project nor an export.

| Display | Faces | Edges |
|---|---|---|
| Shaded | As they are | None, but those of what is selected or under the pointer |
| Shaded with edges | As they are | Those that can be seen |
| Wireframe | None | All |
| X-ray | 30 % of the opacity the body has (`XRAY_ALPHA`) | All |

What it applies to:

- **Every body of the 3D view**: parts, placed parts and folded sub-assemblies, the exploded view, the final result, the variants, a part turned for the
  print bed, and a finished circuit board with its parts. A section cuts in all four.
- **Not layers**: the grid, sketches, dimensions, reference pictures, the ghost of a tool, the raw board of a stock and the space of a machine look the same in all
  four. The origin planes do too.
- **Not flat pages**: the page of a circuit board, the preview of a cutting job and the sheets of a drawing are not the 3D view.
- **Not pictures**: those of the steps and of the project always have shading and edges.

Special cases:

- A body without edges, such as a ball or an imported mesh, would be invisible in Wireframe, so it is drawn there as in X-ray.
- A body that is see-through already, such as a reference, becomes fainter in X-ray, as its own opacity is multiplied.
- A face with a colour of its own, such as a [machined one](machined-faces.md), keeps it in X-ray and on a part in front of the selection, as faint as the rest of the
  body. In Wireframe no face is drawn, so such colours do not show; the finish that is written on a machined face does.
- The ghosts of the [view from below](#the-view-from-below) are left out in Wireframe and X-ray, which show all edges anyway.

## Parts in front of the selection

While something is selected in Model or Assembly in one of the two shaded displays, what covers any of it is drawn with 12 % of its colour
(`IN_FRONT_ALPHA`) and dashed edges (R-VIEW-008). There is no workspace Motion yet.

```mermaid
flowchart LR
  drawn["Viewport::drawn()"] --> look["SeeThrough::look()"]
  chosen["Selection::changed()"] --> look
  look -->|"copy of the scene"| find["find_in_front()<br/><small>its own thread</small>"]
  find --> take["SeeThrough::take()"]
  take --> view["Viewport::setInFront()"]
  take --> block["Status block"]
  take -->|"the view moved on"| look
```

- **What counts.** `find_in_front()` draws the selected bodies into cells of a pixel, at most 400 on the longer side, and looks whether another body is nearer in one of
  them. Touching or standing beside is not in front.
- **During a drag** the search goes on with every new place, one search after the other. Parts that a [joint](assembly-joints.md) takes along are not selected, so
  they count when they are in front.
- **No flicker.** A body that was found the last time stays until about two units of the desktop lie between the two on the screen, more when it is far in front.
- **Whole parts.** In Assembly a placed part fades with all its bodies. The parts of a folded sub-assembly fade, and count, one by one.
- **Dashes** start at the end of an edge that comes first in space, whatever the direction of the mesh. Otherwise the front and back edge of a board seen straight
  on, which lie on one another, would fill each other's gaps.
- **In words.** The [status block](status-block.md) says how many parts are see-through and names the first twelve. In high contrast the 12 % can
  hardly be seen on black; there the dashes and the words carry it.

## Layers

A tool that needs the pointer or the keys of the view, or adds to its picture, is a `ViewLayer`. `Viewport::addLayer(layer, rank)` puts it into the view. `ViewLayer::Rank` is the order, and the only place that says it:

| Rank, the highest first | Layer | What it takes |
|---|---|---|
| `Section` | [The section view](section-view.md), while its panel is open | The left button on its arrow, and a click on a face while Pick a face waits; Esc |
| `OpenEdges` | [Where a body that cannot be exported is open](export.md#the-dialog) | Nothing; Esc takes the edges away |
| `SketchEdits` | Changing shapes, and above it [the card of a clash](sketch-rules.md#when-a-rule-clashes) | The left button while one of its tools is on or T is held; T, and the keys of a typed size. While the card is open, it takes every press that is not for the camera |
| `SketchTools` | Drawing shapes, and the [Dimension tool](dimensions.md) | The left button while such a tool is on, with Dimension the right one too; the keys of a typed size |
| `SketchMarks` | [Marks of rules](sketch-rules.md#marks), the [labels of sizes](dimensions.md), the [arrows](sketch-rules.md#arrows), which take nothing, and the picker of rules | The left button on a mark, the right button on a shape, Space, Tab, F2, Alt with an arrow, the menu key and Delete, while no tool is on |
| `SketchPicks` | Selecting and dragging shapes | The left button on a shape while no tool is on; a box drawn on an empty place; Delete for points of splines |
| `Sketch` | `SketchMode`: the open sketch | Nothing; it draws the shapes, the grid and the tint of the face, and [covers the model](sketches.md#the-model-behind-an-open-sketch) |
| `SketchPlacement` | [Where a sketch lies](sketches.md#choosing-a-place) | A click that says where a sketch lies, while one is asked for; it lights the face or plane under the pointer below the shapes |
| `BottomView` | [The view from below](#the-view-from-below) | Nothing; a sketch is drawn over its ghosts |
| `SketchInPlace` | [A selected sketch](#a-selected-sketch), while no sketch is open | A click or a double-click on the drawing of a selected sketch |
| `Ground` | `GroundGrid`: [the ground grid](#the-ground-grid) | Nothing; everything else is drawn over it |
| `ImportedBodies` | [What came from files](import.md#references) | Nothing, and it draws nothing itself: it sets colours and what is hidden |
| | The view itself | Everything else: the corner, the camera, and selecting in the model |

`Viewport::event()` gives an event to `ViewLayers::take()` before it looks at it itself. The table says who is first; this is what happens with each event:

| Event | Who gets it |
|---|---|
| Press, also the second one of a double click | Each layer from the top, until one takes it |
| Movement and release during a press that a layer took | That layer only. What it does not want goes to the view, never to another layer |
| Another button meanwhile | The view |
| Movement without such a press | Each layer from the top, which may keep it; otherwise the view moves the camera, or tells `hover()` to every layer shown |
| A click that came through, as with Alt | `click()` of each layer shown from the top, then the model |
| A box that was drawn over the view | `box()` of each layer shown from the top, until one takes it; then the model, unless a layer covers it |
| Key down, key up, and whether a key is a shortcut | Each layer from the top, until one takes it |
| The keys go elsewhere (`FocusOut`, `WindowDeactivate`) | All layers |
| Wheel, two fingers, pinch, tooltip | Always the view |

- **Taken** means that `press()`, `move()`, `release()`, `key()` or `click()` returned true. Nobody below hears of it then, and the view does nothing.
- **Pan, Orbit, the corner and Alt.** A layer does not take a press while `modes().isOn()`, on `isOnCorner()`, or with Alt. The exception is Alt on an end of a line or arc, which is for drawing on.
- **Drawing** goes from the bottom to the top. The box for selecting and the corner lie above all layers.
- **`coversModel()`.** While one layer returns true, the view finds nothing of the model under the pointer: nothing lights up, and a click or a box selects nothing there. A layer that needs the model all the same asks `Scene::pick()` itself.
- **`setShown(false)`** stops drawing, `hover()` and `click()`. Presses and keys still arrive, so that T is heard; a layer refuses them itself.
- **Going away.** A deleted layer is off the view at once, also in the middle of an event. The rest of its press is then for the view. A view that is deleted first lets go of its layers.
- **Who may keep a reference to the view.** Only what is given to `Viewport::keep()`, or is a member of what is given there. The view deletes it before anything of its own. For the sketch that is [`SketchHelpers`](sketches.md#who-deletes-what).
- **Esc and Enter** are shortcuts and not a matter of the layers. Esc ends the mode, then a panel over the view, then asks `SketchMode::escape()`; Enter in the view asks `SketchMode::enter()`.

A further tool needs a class with the functions it uses, its name at its place in `Rank`, and one `addLayer()`. A tool of the sketch is a member of `SketchHelpers`. `SketchValues` and the parameters panel only follow the size of the view, so they are not layers and keep an event filter for that.

## The ground grid

While no sketch is open, `GroundGrid` draws a grid on the Top plane (z = 0) through the origin, behind the bodies (R-VIEW-016, SCR-SHELL-06.E12).
It is a `ViewLayer` of the lowest rank and a `WorkspaceMode`, made in `workspace_modes.cpp` after `SketchPart`, whose open sketch hides it.

```mermaid
flowchart LR
  camera["The camera"] --> span["grid_span()<br/><small>step, crossing, lines</small>"]
  units["The project's units<br/><small>gridSteps()</small>"] --> span
  span -->|changed| bands["grid_band() four times<br/><small>and the axes outside</small>"]
  bands --> layers["Eight layers at most<br/><small>1 px, depth-tested</small>"]
  layers -->|after the picture| status["StatusBar::setGridStep()<br/><small>\"in · 1/32 · grid 1 in\"</small>"]
```

- **The step** (C3) is that of a sketch: `render::grid_span()` takes the point where the middle of the view meets the plane, the size of a pixel there
  (`Camera::pixel()`), and the smallest step of `grid_step()` that keeps 20 px of the desktop between lines (times the interface scale), in the steps
  that `gridSteps()` of `sketch_canvas.h` gives for the project's units. `SketchCanvas::drawGrid()` and `GroundGrid` share it; the sketch asks for 1.5
  times the diagonal, the ground for 0.75 of it on each side.
- **The extent** (C4) is a square of 1.5 times the view's diagonal about the crossing nearest to that point, rounded up to a whole step. It fades in
  four bands (`BANDS`, `FADE`): the inner three quarters whole, then 5/6, 1/2 and 1/6 of its strength out to the edge. `render::grid_band()` makes the
  lines of a band between two squares, a line through the inner square cut in two, and keeps the lines through the origin apart.
- **The colours** (C1, C2): the lines in the theme's `grid` colour; the X line in the axis red and the Y line in the axis green at half strength, a
  quarter in the outer quarter. A `Layer` has one colour, so the grid is at most eight layers: four bands and four axis pieces. The renderer's table
  therefore has 32 layers now, so that two sketches drawn in place (11 each) still fit.
- **Behind the bodies**: the layers are not `over`, so the depth test hides them where a body is nearer; they are only pulled 1.5 px towards the eye, as
  every line is.
- **Near the plane** (C5): `GroundGrid::strength()` is 1 while the view looks at the plane at 10° or more, 0 below 3°, and in between in proportion.
  At 0 nothing is drawn, nor when the middle of the view does not meet the plane in front of the camera.
- **Made again only when it changes**: the bands are kept while `grid_span()` gives the same step, crossing and number of lines. A picture then only
  adds the layers (C9; under 0.2 ms on the computer of [Measured](#measured)).
- **The status bar** (C6, SCR-SHELL-04.E2): the step of the last picture, in the project's units ("1/4 in", "20 mm"), is handed on after the picture by
  a queued call and `announce()`; `StartWindow::showStatus()` gives it to `StatusBar::setGridStep()`, which writes "in · 1/32 · grid 1/4 in". No
  grid drawn, no step.
- **View ▸ Show grid** (C7, C8, SCR-SHELL-06.E13) is a checkable `QAction` of `GroundGrid`, on the View menu through `menuItems()`. It sets
  `Settings::setShowsGrid()`, a setting of the member's [profile](units-and-types.md#the-profile-of-a-member) (`groundGrid`, on at first); the project
  file knows nothing of it. There is no button in the view.

## A selected sketch

A sketch chosen in the model tree or on its card in the Sketches tab (Shift+click adds it or takes it out, in either list) is an item of the selection,
of kind body with the sketch's ID. `SketchInPlace` draws each selected sketch while no sketch is open (R-SKT-047), from `readSketch()`, kept until the project,
its features, bodies or units change:

- **The plane**: a rectangle along the sketch's axes, 15 % of the larger side of its shapes beyond them, or 100 × 100 mm about the origin for an empty
  sketch (`render::ORIGIN_PLANES`); the plane colour at 12 % with a 1 px border. Construction lines do not count.
- **The shapes**: the curves 2 px wide in the accent colour, the closed regions (`regionFills()` of `sketch_canvas`) at 15 %.
- **The arrows**: X red, Y green, the normal blue, each 40 units of the view long at the depth of the origin, with a head of 8; they are made again
  when the size of a unit changes.
- **Hidden parts**: the same lines again in dashes of 6 with gaps of 4, at half strength and drawn over everything (`over`), so where a body is in front
  only the dashes show, and elsewhere they lie on the solid lines.
- **The label**: the sketch's name and what it lies on, the face in the core's words (`face_words` of the view `sketch`, from `naming::words`), centred 4 units under the
  corner lowest in the view, above it where there is no room, kept inside the view. It is a picture in the frame (`render::Label`, painted with Qt and handed over by `renderImage()`); a hidden `QLabel`
  named `SCR-MODEL-01.E7` with the same text, where the picture is, is for screen readers and tests. The renderer draws labels last (unless `Label::under` names a layer that comes over them, as for the [rulers](sketches.md#the-rulers)), over
  the planes and bodies, so the label can be read from every side. Where the renderer draws into the window (`drawsIntoWindow()`), Qt would
  paint the place of that widget as an empty box over the picture, a moment behind the camera; `Viewport::keepUnseen()` gives it a window of
  its own that stays unseen, as the view corner has, and the labels of the [view from below](#the-view-from-below) get the same (#250).

A sketch takes 11 of the renderer's 32 layers (one fewer with no closed region), so at most two are drawn at a time. The camera does not move. A sketch
whose face is lost is drawn where it last lay, labelled "· lost its face".

**Picking the drawing** (C10 to C12, SCR-MODEL-01.I5, #240). `SketchInPlace::drawingAt()` finds the selected sketch under a point, among those
draw() shows (the selection, at most two, also before the next picture): its curves within 6 units (`curveAt()` of `region_pick`, construction
lines left out), then its closed regions (`visibleRegionAt()`), then its label, then its rectangle. A face of a body in front of a curve or a region
wins (`isHiddenAt()` of `region_pick`, which `visibleRegionAt()` also uses); the rectangle counts only where the view's own `pick()` finds nothing of
a body, so a face, edge or vertex seen through it is still selected. Of two rectangles the nearer one wins.

- `hover()` keeps the sketch under the pointer; `draw()` then draws its curves 3 units wide in the hover colour and lights nothing of the model.
- `press()` notes whether Shift is held; `click()` then sets the selection to that sketch alone, or with Shift takes it out (`Selection::toggle()`),
  and the view does not clear it. A click beside the drawing goes to the model: on a part it
  selects that, as any pick does.
- A selected sketch is kept on a click where no part is (#257, SRC-40): a layer may answer `keepsSelection()`, and `SketchInPlace` does while no
  sketch is open and one is selected; `ViewLayers::keepsSelection()` asks the shown layers, and `Viewport::mouseReleaseEvent()` then does not
  clear the selection on a click, plain or with Shift, that picks nothing, nor select the empty set of a box drag that encloses or crosses no part
  (#251), also one within the sketch's label or drawing. A box that holds parts selects them. Esc, another pick, Shift+click on the drawing and the
  lists still change it.
- A double-click (`press()` with `twice`) takes the press and emits `openWanted()`, on the next turn of the event loop; `SketchPart` opens the sketch as for the model tree.
- Leaving a sketch selects it (#256, C13): `SketchMode::finish()`, which Finish sketch, Esc with nothing picked and `SketchPart::workspaceLeft()`
  all end in, sets the selection to the sketch just left, unless it was empty and is removed. `ModelTree::showSketches()`, which lists the cards again
  to mark or unmark "(open)", sets the current card with `QItemSelectionModel::NoUpdate`: it used to select it, and so select that sketch in the
  model, whichever card was current. Opening a sketch from the Sketches tab therefore no longer leaves it selected, and Esc finishes it.

## Selecting

`pick()` looks for a vertex within 6 units of the desktop, times the [interface scale](window.md#interface-scale), then for an edge, then for a face. Vertices and edges hidden by a face are skipped. An
`Item` is the ID of a feature, a kind, and the number that the mesh gives the face, edge or vertex.

**Through what is in front.** The first line is about the two shaded displays; the others differ:

| Where | What a click takes |
|---|---|
| A see-through part, with the selected part behind it at that place | The selected part, or its face, edge or vertex there |
| A see-through part anywhere else | The see-through part, which is then selected itself |
| Wireframe and X-ray | The vertices and edges within reach, hidden ones too, then the faces from the front to the back: each further click at the same place takes the next one, and after the last the first again |
| The same in Assembly | One placed part or folded sub-assembly after the other |

Moving the pointer away or the camera begins from the front again. A double-click means the body that its first click took. A chosen part in Assembly can be dragged
although others are in front of it. A tool that asks for a face or an edge takes the first one in all four displays: the joint tool, Mark as machined, the offers for a
dropped part. The zero and the blank of a [machining job](machining-jobs.md) go by the shape alone and do not depend on the display either. `Scene::pick_all()` gives the list, and `Scene::set_seen_through()` tells
`pick()` what it may look through.

A tree of boxes over the triangles makes the search short. It is built when a body is searched for the first time.

**No gaps between triangles** (C9). `TriangleAim` in `scene_inside.h` tells by three signs on which side of each side of a triangle the ray passes. Two triangles
that share a side work with the same numbers there, so a ray on the side belongs to both, and none passes between them. No tolerance is involved: a
point 0.000001 mm beside a face is beside it. The method is that of S. Woop, C. Benthin and I. Wald, *Watertight Ray/Triangle Intersection* (JCGT 2013). `BoxAim` lets a ray in
that runs exactly along the side of a box of the tree, which is common in a straight view without perspective. `pick()`, `pick_all()`, the cut faces
of a [section](section-view.md), the ghosts and every tool that asks for a face use these two. Do not join the two products in `TriangleAim::side_of()` to one
expression: the compiler may then round them differently for the two triangles, and gaps come back.

### Narrow faces

On a face, an edge or a corner gets at most a third of the face's width from its side (R-VIEW-003 C1), so the middle third of a strip a few pixels wide is
the face. `Scene::pick_seen()` measures the distance to the edge and to the one across from it. Beside the face the 6 units stay, and so do they on a face wider than 18.

## Measured

On an Apple M5 Pro with macOS 27.2, a release build:

| What | Asked for | Measured |
|---|---|---|
| A changed block drawn after the command | 100 ms | 1 to 12 ms |
| Finding what is under the pointer, 200 points on a block | 50 ms | 0.01 ms at most |
| The same on 500,000 triangles | 50 ms | 38 ms the first time, then under 0.001 ms |
| A jump to a view | 300 ms | 210 ms |
| Finding the ghosts of 100 blind holes, on their own thread | - | 9.8 ms |
| The same in 500,000 triangles, the first time | - | 40 ms |
| What the label, marks and ghosts add to a picture on the thread of the window | - | 0.001 ms |
| What the ground grid adds to a picture while the view turns and zooms | 60 pictures per second | 0.18 ms (median) |
| A lost device, until the model is drawn again | 2 s | 10 ms |
| 501,264 triangles in a window of 3840 × 2110 pixels | 60 pictures per second | 114, about as fast as the screen |

This is not the hardware floor of R-APP-024; that computer has not been tried. Orbits of 500,000 and 2 million triangles, and the start, are on [Speed on the hardware floor](performance.md).

## Tests

| Program | What it needs |
|---|---|
| `scene_tests` (label `core`) | Nothing |
| `viewport_render_test`, `viewport_camera_test`, `viewport_pick_test` | A graphics device, no display. They share `tests/shell/viewport_fixture.h`; `viewport_render_test` runs a second time at 200 % scale as `shell.viewport_render_test_at_200_percent` |
| `viewport_buttons_test` | A graphics device, no display. Pan and Orbit in the whole window: moving, the ways out, names and keys; the size of the row at 1280 x 800 with the cube and with the axes (R-VIEW-015 TC-3) |
| `viewport_row_test` | A graphics device, no display. The row of buttons: place, size, frames, pictures, contrast over the model in three themes, tooltips, names and tab order; a second time at 200 % as `shell.viewport_row_test_at_200_percent` |
| `InFront.*` in `tests/render/in_front_test.cpp` | Nothing. What is in front, thin, small, touching or beside; the margin against flicker; a section |
| `viewport_display_test` | A graphics device, no display. R-VIEW-007 TC-1 and TC-2: the four displays in three themes read from the picture, one for each workspace, the two menus, clicks through a housing, double-clicks, and a section; a second time at 200 %. With `HACKCAD_TEST_PICTURES` set to a folder it saves its windows there |
| `viewport_see_through_test` | A graphics device, no display. R-VIEW-008 TC-1 and TC-2 in Model and Assembly in three themes: fill and dashes, the words, the 100 ms, clicks through the apron, dragging the panel, also along a joint with a part that comes along and in each display, folded sub-assemblies; a second time at 200 % and with the same pictures |
| `viewport_axes_test` | A graphics device, no display. The axis widget in the whole window: the choice, places and colours, free rotation, back to upright, names and keys |
| `viewport_bottom_test` | A graphics device, no display. The view from below in the whole window: every way in and out, the marks, the ghosts in three themes, a sketch on the bottom, rebuilds, and that no control is covered; parts of it a second time at 200 % as `shell.viewport_bottom_test_at_200_percent`. With `HACKCAD_BOTTOM_PICTURES` set to a folder, `pictures` saves pictures there |
| `viewport_drawing_test` | A graphics device, no display. [Drawing in a sketch](sketch-drawing.md) in the whole window |
| `viewport_edit_test` | A graphics device, no display. [Changing a sketch](sketch-editing.md) in the whole window |
| `viewport_dimension_test` | A graphics device, no display. [Dimensions of a sketch](dimensions.md) in the whole window; a second time at 200 % |
| `viewport_order_test` | A graphics device, no display. Who gets the pointer and the keys while a sketch is open, and that the camera gets the rest |
| `view_layer_test` | Nothing. The rules of the [layers](#layers): order, keeping a press, and either side deleted first |
| `viewport_sketch_test` | A graphics device, no display. [Sketches](sketches.md) in the whole window |
| `viewport_bodies_test` | A graphics device, no display. The bodies hidden in a sketch (R-SKT-048); a second time at 200 % |
| `viewport_status_block_test` | A graphics device, no display. [The status block](status-block.md); a second time at 200 % |
| `viewport_section_test` | A graphics device, no display. [The section view](section-view.md); a second time at 200 % |
| `viewport_label_test` | A graphics device; no display, and with a display as `shell.viewport_label_test_in_window` (`QT_QPA_PLATFORM` naming the window system). The label of a sketch drawn in place read from the picture over the origin planes, from four sides, in three themes (R-SKT-047 TC-7), and that no widget Qt paints covers it; a second time at 200 % |
| `viewport_sketch_place_test` | A graphics device, no display. A selected sketch drawn in place (R-SKT-047 TC-1 to TC-5), clicks and boxes on that drawing (TC-6, TC-8, TC-9), and the sketch just left kept selected (TC-10); TC-2 to TC-5 a second time at 200 % |
| `viewport_ghost_test` | A graphics device, no display. The ghost and the arrow of the model tools (R-FEAT-009); a second time at 200 % |
| `viewport_grid_test` | A graphics device, no display. The ground grid (R-VIEW-016 TC-1 to TC-4): its layers and colours, that a board hides it, the steps and the status bar at four zooms, the fade near the plane and in a sketch, and the member's setting across a restart; TC-1 and TC-2 a second time at 200 %. The window of `viewport_fixture.h`, which the other viewport tests share, turns the grid off, as they read the bodies from the picture |
| `viewport_step_framing_test` | A graphics device, no display. R-VIEW-017 TC-1 to TC-5 on a board with a block: every way of choosing a step, a step near the middle, backing out and not in, the area of each kind of step, less motion, the member's own move, hover and the Split view. R-VIEW-018 TC-1 to TC-3: Shift+F and the menu item with a step, faces and nothing selected, Zoom to fit on a step at the end and rolled back, and the checkbox unchecked. The 300 ms of C7 is checked only where the build is optimised |
| `viewport_detail_test` | A graphics device, no display. Lighter meshes while the camera moves (R-APP-912 TC-1, TC-2); see [Speed on the hardware floor](performance.md) |
| `viewport_window_test` | A graphics device and a display. Opens windows for two seconds; with the ground grid on, its orbit at 60 pictures per second covers R-VIEW-016 C9 |

Without a device the programs that need one are reported as skipped, with the reason. Where `HACKCAD_REQUIRE_GRAPHICS=1` is set, they fail instead; see
[Automatic builds](ci.md). Bodies that no command can make yet come from `tests/render/meshes.h`, or from the kernel by `tests/render/solids.h`.

## Known limits

- R-VIEW-001.C1: no drawing into a Wayland window; the picture is copied instead. `QT_QPA_PLATFORM=xcb` avoids that.
- R-VIEW-002.C3: where the system reports no phases of a two-finger drag, it looks like a wheel. With Alt it then turns only about the vertical.
- R-VIEW-002.C12: some window managers on Linux keep Alt and left drag for moving windows. HackCAD then gets no drag.
- Scrolling with keys was tested with made events only, not yet with a real trackpad or wheel on any system.
- The buttons of the row were tested with made events; their names were not yet heard with a screen reader.
- On macOS Tab reaches the buttons, and so shows their tooltips, only with "Keyboard navigation" on in the system's settings. Qt follows that setting.
- R-VIEW-004: the ghosts of holes and slots are tested with shapes that the kernel makes for the test, not with a hole step. A sketch was tested with a block on the top.
- R-VIEW-004.C5: a hidden edge cannot be clicked from below; it has to be projected from another view.
- The axis widget was tested with made events; its names were not yet heard with a screen reader.
- Sheets of a [drawing](drawings.md) do not show the selection of the model.
- A-REND-1.K2: lighter meshes are used only while the camera moves; they are made on the thread of the window the first time it moves (about 0.1 s for 2 million triangles here). See [Speed on the hardware floor](performance.md).
- A-UI-1.K2: meshes are made on the [thread of the core](rebuilding.md), but copied and given to the graphics card on that of the window. A very large body still holds it up for that long.
- The number of a face may belong to another face after a change of shape. A [sketch](sketches.md) therefore keeps a name, not a number. How the names of faces work is on [Names of faces and edges](naming.md).
- Two bodies with a common face flicker or show either one, because nothing joins them.
- R-SKT-047: at most two selected sketches are drawn in place at a time (11 of the renderer's 32 layers each, and 8 for the ground grid). A sketch that is not selected cannot be picked in the view, only in the model tree and the Sketches tab.
- R-VIEW-018: tested with made events; the setting is read back by a new `Settings`, not across a real restart.
- R-VIEW-017: tested with made events. A sketch on a face that a later step changes is drawn a few millimetres elsewhere at the end of the history than
  when rolled back to it, and a face sketch before a failed step falls back to the default plane; the area follows the sketch as it is drawn then.
- R-VIEW-007 C3: only selecting goes on to what is behind; a tool that asks for a face or an edge takes the first one. Two quick clicks count as a double-click.
- R-VIEW-008: a part that surrounds the selection fades as a whole, also its walls behind the selection.
- R-VIEW-008 C3: a part that touches the selected one has no gap to it, so once found it can stay see-through after a turn or another size of the window although
  it hides nothing any more, until the two are apart on the screen or something else is selected.
- The displays and see-through parts were tested with made events, not yet by hand.
- Not built: looks, and stepping through faces with the arrow keys (SCR-SHELL-06.E6 and A1).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The words of the selection hint as the app says them (audit, #402) |
| 2 | 2027-01-02 | `view_layer.h`: one declaration of the overrides of layers that take presses; nothing visible changed (refactor, #463) |
