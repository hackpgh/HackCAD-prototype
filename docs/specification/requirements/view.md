---
title: "Requirements: Viewport and display"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.VIEW
---

# Requirements: Viewport and display

### R-VIEW-001 — Draw the model in the window

**Requires:** R-APP-003

**Requirement.** The 3D view is drawn by one WebGPU renderer (Dawn) inside the Qt window, using Metal, Direct3D 12 or Vulkan depending on the system. It draws shaded triangles and edge lines from the meshes the core supplies and never touches exact geometry. A changed body appears within 0.1 seconds of the core reporting it. Window size and screen scale are followed, so everything stays sharp. If the graphics device is lost, for example after a driver update or sleep, it is created again and nothing is lost. If the computer has no suitable graphics device, a message says so, and the project can still be saved. The same scene can also be drawn into an image, which tests, step pictures and thumbnails use.

On Linux the renderer draws into X11 windows. Under Wayland, where drawing into Qt's window is not built yet, the view shows the off-screen image instead: the same picture, with the extra work of copying it.

**Rationale.** One renderer for every system and later shell (SRC-15#p44).

**Verification.** Image checks on the three systems in CI.

---

### R-VIEW-002 — Move the camera

**Requires:** R-VIEW-001

**Requirement.** The middle mouse button orbits, with Shift it pans, and the wheel zooms towards the pointer. A setting offers Fusion style instead, where the middle button pans and Shift with it orbits. Scrolling zooms in both styles, on a wheel and on a trackpad alike: holding Option (Alt on Windows and Linux) turns scrolling into orbiting, and holding Control turns it into panning; a pinch zooms. A wheel notch with Option turns the view by 15° about the vertical, and with Control moves it by a tenth of the viewport's height. A left drag with Option behaves exactly like the middle button, so a trackpad or a two-button mouse can do everything. Settings › Navigation lists all of this. The view turns around what is under the pointer and keeps "up" upright. The keys 1 to 7 go to front, top, right, isometric, back, bottom and left, and so does the view cube. O switches between perspective and orthographic without a jump in size. A jump is animated for at most 0.3 seconds. "Zoom to fit" frames the selection or the whole model. A model that the member has not looked at from elsewhere yet stays framed by itself, so a first body is always in view whatever its size.

Qt on macOS reports the Command key as Control and the Control key as Meta, so C11 names the modifiers Qt reports. Windows and Linux turn Alt + wheel into a sideways step, which is why C10 takes the step from either axis. macOS turns Shift + wheel sideways too, so there it pans sideways, as a tilt wheel does. A wheel turned up with Option turns the view as two fingers dragged to the right do.

A two-finger drag goes on by itself after the fingers lift. C14 keeps it from changing from one move to another halfway when a key is let go. On Windows and Linux a menu bar takes the keyboard when Alt is pressed and released by itself, and Qt does not count the wheel as a use of Alt; C15 is about that.

Assumed: SketchUp style as the default (the UX design leaves this open, SRC-16#p35); the order of keys 5 to 7; the 0.3 seconds; 15° and a tenth of the height per wheel notch. The scroll mapping is the developer's (SRC-34). Support for a 3D mouse is also an open question and is not included.

**Drag to orbit (SRC-41).** After testing, a plain left drag orbits, Option (Alt) + left drag pans, and the selection box moves to Shift + left drag (R-VIEW-003.C6); on a trackpad a two-finger drag that begins sideways pans, one that begins up or down zooms, and a mouse wheel's sideways notch pans. As built (#267): a first movement exactly as much sideways as up or down pans; a zoom follows only the up-and-down movement of the fingers, so one that drifts sideways neither pans nor zooms by it; a wheel decides at every notch, by the axis that moved more. Option + left drag no longer copies the middle button: it pans in both styles, so Option + Shift + drag has no meaning of its own. The box gesture is provisional: the developer will decide again with testers' feedback.

**Rationale.** Members arrive from both SketchUp and Fusion, and navigation is the first thing that feels wrong. Scrolling means zooming in nearly every application, and many laptops and mice have no middle button (SRC-34).

**Verification.** Qt Test with simulated input, reading the camera.

**Choosing a step ends the first framing (SRC-42).** A new project keeps its whole model framed until the member moves the camera; choosing a step now ends it too, because from then on the view follows the chosen step (R-VIEW-017) and must not jump back to the whole model at the next rebuild.

The change of C3, C10, C12, C13 and C16 to C18 was recorded in CR-6 under #269 and released in specification 0.18.0, one release for #264 to #269; the code of the two-finger drag and the wheel (C3, C10, C14, C17) is of #267, and that of the left drag, its hint and the Navigation page (C12, C13, C16, C18) of #268.

---

### R-VIEW-003 — Highlight and select

**Requires:** R-VIEW-001

**Requirement.** The face, edge or corner point under the pointer lights up in light blue. Close to an edge or point (within 6 px, assumed) that one wins over the face. On a face so narrow that its two edges would leave no room, each gets a third of the width at most, so the middle third is always the face; beside the face the 6 px stay. A click selects exactly what was lit and shows it in blue with a thicker outline. Shift adds or removes; empty space or Esc clears. A double-click takes a chain of tangent edges or the whole body. Dragging a box from left to right takes the bodies that lie inside it; from right to left it also takes those it touches. A box never takes single faces or edges. There is one selection for the whole project, shared by the tree, the view, the timeline and all workspaces. What no longer exists is not selected any more.

**Rationale.** Every tool starts with a selection, so members must see what they are about to pick (SRC-16#p1).

**Verification.** Qt Test with simulated pointer moves.

**The box moves to Shift + drag (SRC-41).** A plain left drag now orbits (R-VIEW-002.C16), so the selection box is drawn with Shift held. It replaces the selection, as the plain box did, rather than adding to it; a selected sketch is kept by a box that holds no part (R-SKT-047.C8). The developer chose to try this gesture and decide further with testers' feedback.

**No gaps in a face (SRC-45).** A face is drawn as triangles. Looking straight at a face without perspective, a click exactly on the line between two of them used to select nothing. The line belongs to the face like every other point of it (C9).

---

### R-VIEW-004 — Labelled bottom view

**Requires:** R-VIEW-002

**Requirement.** Looking from below shows the label "Bottom (flipped on X)". The part is turned over about its X axis: left stays left, and front and back change places. "FRONT" and "BACK" mark the matching edges. The outlines of features on the top show as faint ghosts and hidden pockets as dashed lines, so something underneath can be lined up with them. The ghosts are only for looking; a sketch lines up with them by projecting the wanted edge. All of it disappears when the view turns away.

A view from straight below can be turned about the vertical, and then front and back are no longer at the top and bottom of the picture; therefore the front has to be at the upper side too. A ghost is an edge beside a face that looks up and that the model hides from below. Dashes are for what goes into the top (pockets, slots, blind holes), dots for what stands on it and for steps. The rim of a through hole can be seen through the hole, so it needs no ghost. An edge that is hidden from below cannot be clicked there: it is projected from the top view, and the sketch then snaps to it from below too. Label and marks give way to the controls of the view; in a view too small for them they are left out.

**Rationale.** Recessing the underside of the router table (SRC-20#p13, step 11) is where members mirrored their work by mistake (UF-25).

**Verification.** Qt Test on a plate as in step 11 of the router table top, made with the kernel because no command makes holes or slots yet.

---

### R-VIEW-005 — Status block

**Requires:** R-VIEW-001, R-TYPE-009

**Requirement.** A small pill in the lower-right corner of the view counts what is special about it, such as "2 REF · 2 free". Zero counts are left out, and with nothing to report there is no pill. A click or B opens it. It then lists each reference with its source and whether it is linked, with buttons to show or hide it, copy it into the open sketch or remove it; then the free parts; and whether parts in front are see-through. Hiding is not removing: a hidden reference still counts. The block closes when the pointer leaves it or another tool starts. When a project is opened, it starts in the state the member last chose. Other parts of the app can add their own line, such as unmade connections on a board.

**As built (#63).** Only references are reported, and only those of the open sketch. Free parts and see-through come with assemblies (C4 is partly met until then); any part of the app can already add its count and its list (C7). A reference whose source is gone reads "Source lost". Moving the pointer away closes the block after a moment, and neither that nor another tool changes what the member last chose. With only counts and no list, the pill is shown but there is nothing to open.

**Rationale.** Overlays had no home, and members lost track of them (UF-112).

**Verification.** Qt Test with test entries.

---

### R-VIEW-006 — Section view in the viewport

**Requires:** R-VIEW-002

**Requirement.** View ▸ Section slices the view along the front, top or right plane or a picked flat face. The plane can be moved by dragging or by typing an offset, and flipped. Everything on one side is hidden, and the cut faces are filled in the body's colour with diagonal hatching. The slice follows the drag smoothly and is accurate to 0.1 mm for parts up to 500 mm (assumed). Nothing changes in the model, its history or any export. Only what is still visible can be picked. When the panel is closed a chip shows that a section is on; a click on it opens the panel again, where "Close section" ends it.

Section views on drawing sheets belong to F-DRW-2.

**Rationale.** Walls, lips and gaps can be checked before printing. The fit preview uses the same slice (UF-16).

**Verification.** Qt Test that measures the drawn section.

---

### R-VIEW-007 — Display modes

**Requires:** R-VIEW-003

**Requirement.** The model can be shown shaded, shaded with edges (the default, assumed), as a wireframe or as an x-ray. X-ray draws all faces at 30 % opacity (assumed) with every edge visible; wireframe draws only edges. In both, hidden items can be picked, and clicking again at the same place moves on to the next item behind. The current mode is always named. Each workspace keeps its own mode while the project is open. Modes never change the model, the selection or an export.

A face with a colour of its own has the colour of its body in x-ray. A section cuts in every mode. The bottom view leaves out its ghost edges in x-ray and wireframe, which show every edge anyway. In x-ray and wireframe the vertices and edges close to the pointer come first, hidden ones too, then the faces from the front to the back. A tool that asks for a face or an edge takes the first one under the pointer in x-ray and wireframe too; only selecting goes on to what is behind.

**Rationale.** Assemblies hide their most important parts; the modes are a Must (VW-3).

**Verification.** Image checks and picking tests.

---

### R-VIEW-008 — See-through parts in front of the selection

**Requires:** R-VIEW-005, R-VIEW-007

**Requirement.** When a part is selected or moving, every part that covers any of it on screen is drawn see-through: a fill of about 12 % in its own colour and dashed edges. The selection stays solid with its blue outline, and all other parts look normal. This follows the camera, the selection and the motion within 0.1 seconds, without flicker. It applies when modelling, assembling and testing motion, and ends when the selection is cleared. The status block says "Parts in front are see-through". A click where the selected part is visible through a faded one picks the selected part, so it can be dragged (assumed).

**Rationale.** In the coffee table tutorial (SRC-26#p14, step 13) the mechanism moves behind the front apron (UF-80).

**Verification.** Image checks on a small assembly.

**As built (#107).** Model and Assembly fade what is in front; the workspace Motion is not built yet. A part counts as in front when it is nearer to the eye than the selection somewhere on the screen, by more than a small margin; a part that was in front keeps its state within that margin, so nothing flickers. In Assembly a placed part fades as a whole, also inside a folded sub-assembly, whose parts count one by one. The search runs beside the window, which never waits for it.

---

### R-VIEW-009 — Appearance materials

**Requires:** R-VIEW-007

**Requirement.** With View ▸ Realistic on, bodies look like their material. The shipped appearances are walnut, maple, oak, cherry, pine, birch plywood and MDF; aluminium, steel and brass; translucent white PETG and translucent clear; and a glowing one with colour and brightness. Wood grain runs along the direction recorded for the part, at true scale, with end grain on the cut ends. Things behind a translucent body show through, dimmed and tinted, and a glowing part lights the translucent bodies beside it. Everything is included in the app and runs at 30 frames per second or more on a lab PC (assumed). An appearance is stored on the body, can be undone, and changes no shape and no export.

Walnut, maple and translucent PETG come from the tutorials; the rest of the list is assumed.

**Rationale.** Species and grain change how furniture looks more than any dimension (SRC-26#p16, step 15).

**Verification.** Image checks, and a look by a person.

---

### R-VIEW-010 — Show print colours or materials

**Requires:** R-VIEW-009

**Requirement.** The View menu has "Show print colours" and "Show materials". Print colours draw each body and face opaque in its filament's colour, and bodies that are not printed in grey. Materials draw the appearances. The Print workspace starts with print colours and the others with materials (assumed). The choice is kept per workspace while the project is open and changes nothing that is stored.

This is a Could item (UF-79).

**Rationale.** In the toaster tutorial a translucent window hides nothing in real life, but on screen it is easy to overlook; its filament colour shows that it is there.

**Verification.** Qt Test with image checks.

---

### R-VIEW-011 — Exact measurements between picked geometry

**Requirement.** The core answers one question: what is the size of this, or the distance and angle between these two? It uses the exact shape, never the triangles on screen, so a hole's diameter is its true diameter.

- **One pick** gives an edge's length, a round edge's or face's radius and diameter, a flat face's area, or a corner's position.
- **Two picks** give the smallest distance, the two nearest points, and the difference along X, Y and Z.
- **Two round things** also give the distance between their centres or axes.
- **Two straight or flat things** that are not parallel also give their angle, from 0° to 90°, and its other side (45° and 135°). Parallel things give only a distance.
- **Parts in an assembly** are measured where they stand.
- **Touching** things give 0, and the answer says whether the bodies only touch or overlap.

Values are exact to 0.0001 mm and 0.001° for bodies up to 2000 mm. A pick that no longer exists gives an error, not a number. Asking changes nothing in the project.

**Rationale.** Members trust the number and cut to it. Measuring the display mesh would report a round hole as slightly too small. The angle between two faces has two valid readings, so both are returned. The accuracy, the parallel limit and the area of a face are assumed; the reference guide names only distance, angle and radius (SRC-18#p28).

**Verification.** GoogleTest on solids whose sizes are known.

---

### R-VIEW-012 — Measure tool

**Requires:** R-VIEW-011, R-VIEW-004

**Requirement.** Measure starts from the toolbar, the View menu, command search or Shift+M, and also works while a sketch is open; there it starts from the toolbar, menu or search, as Shift+M is Midpoint inside a sketch (#144). The first click shows that thing's own size. The second shows the distance or angle between the two, with a grey line or arc and a label in the viewport. The next click starts over, so several sizes can be checked in a row. Esc clears, and a second Esc or "Done" closes the tool.

Values use the project's units and decimals and can be copied. If the model changes, the value follows; if a picked edge no longer exists, the panel says so instead of showing an old number. Nothing is added to the history or the file, and an open sketch continues where it was.

**Rationale.** The reference guide gives Measure the key M (SRC-18#p28), but M is Joint in the UX design (SRC-16#p34). Shift+M keeps both without giving a key two meanings. The grey matches reference dimensions, which are also values that drive nothing. The 100 ms limit, the key and the Copy button are assumed.

**Verification.** Qt Test drives the picks and checks the label, the clipboard and the unsaved-change mark.

---

### R-VIEW-013 — Pan and Orbit buttons

**Requires:** R-VIEW-002

**Requirement.** Two of the icons under the corner widget (R-VIEW-015), a hand for "Pan" and turning arrows for "Orbit", make the left button move the camera: while one is on, a left drag pans or orbits exactly as the middle button would, nothing is selected or highlighted, the pointer shows the mode, and the hint bar says how to stop. A second click, Esc, starting a tool, changing workspace or opening another project ends it; that Esc keeps the selection. The middle button, the wheel, the trackpad and Option + left drag still work as always.

**Rationale.** The developer asked for a pan tool (SRC-34): a visible control any member finds, which needs no middle button and no modifier knowledge, and which never clashes with selection because selection is off while it is on. Option + left drag (R-VIEW-002.C12) is the fast way for those who know it.

**Verification.** Qt Test with simulated input, reading the camera, the selection, the cursor and the hint bar.

---

### R-VIEW-014 — Axis widget and free rotation

**Requires:** R-VIEW-002, R-TYPE-009

**Requirement.** The corner shows the view cube or the axis widget, one at a time, by the member's choice; a small button under it swaps them, and the choice follows the member to every project. The axis widget is a ring with coloured balls, X red, Y green and Z blue, larger and lettered on the positive ends. Dragging it turns the model freely like a ball in the hand: the horizon may tilt and the model may turn over. A click on a ball goes to that side's standard view, upright. Any other orbit first turns the model upright again and then orbits as usual, so only the widget ever tilts the view.

Upright means the model's up direction, +Z, points up on the screen; a view straight down or up keeps its own turn about the view direction from the standard views. The camera, which today holds only an azimuth and an elevation, needs a full orientation for C4.

**Rationale.** The developer asked for free rotation with a Blender-style widget for complex parts (SRC-34), and decided that it is the only way to tilt the view, so members cannot get lost upside down by accident.

**Verification.** Qt Test with simulated input, reading the camera and the member's settings.

---

### R-VIEW-015 — Icon buttons under the corner widget

**Requires:** R-VIEW-002, R-VIEW-013, R-VIEW-014

**Requirement.** Four small pictures stand in one row directly under the view cube or the axis widget: the other widget, a hand, turning arrows, and a floor grid whose lines run together or stay parallel (SRC-36). They have no words and no frame until a member points at them, reaches them with Tab or turns one on. A tooltip says what each does and names the key or gesture that does the same. It stands just under the row, so that the other pictures stay in sight, and goes when what it says is no longer true.

**Rationale.** The first build had buttons with words in three rows. The developer found them overly large and distracting (SRC-35). The view belongs to the model; the words are only needed until a member knows the pictures.

C9 is there because buttons without a background may have the model behind them: a thin outline in the background's colour around the picture is one way to meet it. The display mode button of R-VIEW-007 joins the row when it is built.

C11 is the size of the row as built: four buttons of 24 px with 2 px between them are 102 × 24 px at 100 %. Below 1440 px the side panels become rails, so the 3D view of a 1280 × 800 window is about 1200 px wide and the row takes about 8.5 % of it; its height is a little over 3 % of the view.

**Verification.** Qt Test reads positions, sizes, names and tooltips, and the contrast from a rendered picture.

---

### R-VIEW-016 — A grid on the ground plane shows the size of things

**Requires:** R-VIEW-001, R-VIEW-002

**Requirement.** The 3D view shows a light grid on the ground, the Top plane (XY), so that a member can tell the size of what they draw at a glance (SRC-38). The lines are spaced in the project's units, and the spacing grows as the view zooms out so that the lines never crowd; the status bar names the spacing. The lines through the origin are tinted red and green as the X and Y axes are. The grid fades at its edge and when the view looks along the ground, bodies hide it, and it is not drawn while a sketch is open, which has its own. It is on at first and is turned off in the View menu, a choice kept for the member.

**Rationale.** The developer asked for a simple visual reference for the approximate size of a sketch. Newcomer aids are on by default in HackCAD, and controls inside the view stay few and small, so the switch is a menu item and the spacing is told in the status bar rather than written in the view.

**Notes for the builder.** The sketch canvas already draws a grid with `render::grid()` and `render::grid_step()` over the unit steps of `gridSteps()` (sketch_canvas.cpp); the ground grid uses the same, on the Top plane, as a layer of the viewport that is depth-tested and not `over`. The fade of C4 and C5 is the layer's opacity per line or a second, fainter layer at the edge; either meets the clause. The axis colours are those of the axis widget (SCR-SHELL-06.E7).

**Verification.** The grid is read from the view's layers for its plane, colours, step and extent at several zooms in each unit system; the status bar text is compared; the menu choice is read back after a restart.

- TC-1 (Qt Test): The grid lies on the ground, behind bodies.
- TC-2 (Qt Test): The step follows the zoom and the units.
- TC-3 (Qt Test): Looking along the ground, and in a sketch.
- TC-4 (Qt Test): Show grid is kept for the member.

---

### R-VIEW-017 — Bring a chosen step into view

**Requires:** R-VIEW-002, R-HIST-008, R-HIST-011

**Requirement.** When the member chooses a step, the 3D view brings what that step drew or changed to its middle (SRC-42): a sketch's curves, the faces a feature made or changed, or the part when the step has nothing of its own to show. It keeps the direction the member looks from, never comes closer by itself, moves back only when the area does not fit with a margin, and holds still when the area is already near the middle. The move is the short eased turn of the standard views, and instant when the system asks for less motion. Choosing a step also ends the framing of the whole model that a new project starts with (R-VIEW-002 C9).

**Rationale.** Before, choosing a step changed the shape under a camera that stayed where it was, or, in a view the member had never moved, refitted the whole model at once, zooming in and out: either way the result was unpredictable, and a step could land at the edge of the view. The thresholds are recommended defaults: 15 % of the width and height around the middle counts as "near the middle", so small steps do not make the view twitch; the margin of 7.5 % of the smaller side is the room Zoom to fit already leaves (it fills 85 %). Not zooming in keeps the member's sense of scale; a member who wants the step to fill the view has Zoom to fit.

**Notes for the builder.** Today nothing moves the camera when a step is chosen: `Timeline::choose` selects the step's body and rolls back, `ModelTree::select` only selects, and `Viewport::bodiesChanged` refits the whole model only while `m_untouched`. The changed faces of each step are in the view `step_shapes` (`StepShape::Body::changed`), which `StepPictures` already reads with meshes; a sketch's drawing is what the step pictures draw for a sketch (R-HIST-011 C9). `Camera::fit` gives the zoom of C6 when its result is farther back than the current camera; `CameraTurn::goTo` gives the eased turn and the reduced-motion cut of C7. The rectangle of C4 is that of the projected points; in perspective its centre is brought to the middle at the depth of the area's centre.

**Verification.** A part of four steps is stepped through in the history bar and the model tree after the view was turned and zoomed; the camera is read after each move.

- TC-1 (Qt Test): Stepping between steps 3 and 4 centres each.
- TC-2 (Qt Test): A step near the middle does not move the view.
- TC-3 (Qt Test): Back out for a large step, never in for a small one.
- TC-4 (Qt Test): What counts as a step's area.
- TC-5 (Qt Test): Less motion, the member's own move, hover and the Split view.

---

### R-VIEW-018 — Bring into view on demand, and turn the automatic move off

**Requires:** R-VIEW-017

**Requirement.** The move of R-VIEW-017 can be asked for at any time with Shift+F or View ▸ Bring into view: for the chosen steps, else for what is selected, else for the whole model, and even when the area is already near the middle. Zoom to fit, which fills the view, takes a chosen step's area too, rather than the whole model. A checkbox on the Navigation page of Settings turns the automatic move off; it is on at first and kept for the member.

**Rationale.** F, the key the developer suggested, is Fillet in HackCAD, so the recommended key is Shift+F, beside Shift+Z for Zoom to fit; the choice of key is the developer's and can change. There is no button in the view, as controls inside the 3D view stay few and small. The automatic move is a newcomer aid, and newcomer aids are on by default. Zoom to fit had fallen back to the whole model for a step that made no body of its own, such as an extrude joined into an earlier body, because the selection names the step's ID as a body.

**Notes for the builder.** `Viewport::zoomToFit` and `pointsToFit` take the selection; a step's selection item is the body of the step's ID (`bodyOf`), which the scene lacks for a joining step, so the area comes from R-VIEW-017 instead. The setting belongs with `navigation()` in `Settings`.

**Verification.** Shift+F, the menu item and Zoom to fit are tried with a step, faces and nothing selected; the checkbox is unchecked, a step chosen, and the setting read back after a restart.

- TC-1 (Qt Test): Bring into view on demand.
- TC-2 (Qt Test): Zoom to fit frames a joining step.
- TC-3 (Qt Test): The setting turns the automatic move off.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#107): bodies without edges, clicks round again, double-click, the View menu, and what the modes apply to; as built (#107): vertices and edges come before faces when clicking through; audit (#402): test case for the mode on every body, partly tested (#408); as built (#107): the number and names in the status block; Motion once it exists; how what is in front is found; audit (#402): the words of the hint bar as the app says them |
| 0.21.1 | 2026-12-25 | The plane is moved by its arrow or a typed offset (#354); A part reference is not listed as linked; C4 lists the source (#354) |
| 0.21.0 | 2026-12-25 | as built (#69): the two answers to the hint on hidden depths, what counts as a hidden depth, and that the chip of a section opens its panel; a face is found exactly between two of its triangles too (#346, SRC-45); as built (#63): references are listed while their sketch is open; free parts and see-through come with assemblies |
| 0.19.8 | 2026-12-19 | audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution |
| 0.19.5 | 2026-12-19 | as built (#268): the plain-drag hint shows once the project has a step; Option + drag pans also with Shift and while Pan or Orbit is on |
| 0.19.4 | 2026-12-19 | as built (#267): Shift + wheel on macOS pans sideways like a tilt wheel; a tie pans, a zoom follows only the vertical movement, a wheel decides per notch |
| 0.19.0 | 2026-12-19 | New R-VIEW-018: Bring into view on demand, and turn the automatic move off; New R-VIEW-017: Bring a chosen step into view; SRC-42 (#271): choosing a step ends the first framing of the whole model (C9, TC-4), as the view now follows the chosen step (R-VIEW-017) |
| 0.18.0 | 2026-12-19 | SRC-41 (#269): rename in place and in Properties (R-APP-028, R-APP-029, R-SKT-038 C6 TC-2); polygon keeps sides and width (R-SKT-052); fields that say they take typing (R-SKT-053); drag orbits, Option+drag pans, sideways two-finger drag and wheel pan, hint (R-VIEW-002 C3 C10 C12 C13 C16-C18, TC-2 TC-5 TC-6 TC-8 TC-9); Shift+drag box, provisional (R-VIEW-003 C6 TC-3, R-SKT-047 C8 TC-9) |
| 0.14.6 | 2026-12-18 | as built (#242): the grid square is about the nearest crossing, rounded up to whole steps, and fades in four bands; the axis lines fade with it; the tests are named |
| 0.14.2 | 2026-12-18 | as built (#144): TC-5 measures the rim of a cut 8 mm hole and deletes the cut, as HackCAD has no fillet yet; the test is named |
| 0.10.12 | 2026-12-16 | as built (#36): the bottom view has the front at its upper side, dotted outlines and dashed pockets, and no ghosts of an outdated model |
| 0.10.1 | 2026-12-15 | audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8 |
| 0.10.0 | 2026-12-15 | the projection icon is a floor grid, with plainer tooltips (SRC-36, #165) |
| 0.9.2 | 2026-12-15 | as built (#163): tooltips keep off the row and go when what they say is no longer true |
| 0.9.0 | 2026-12-15 | view buttons as one row of icons under the corner widget, with tooltips (SRC-35, #163) |
| 0.8.8 | 2026-12-15 | as built (#154): a drag that begins on a ball of the axis widget rotates too, after 4 px; along the ring only the horizon tilts |
| 0.8.7 | 2026-12-15 | as built (#153): just beside the model, an edge or corner in reach of a pick is what a pan or orbit takes hold of |
| 0.8.5 | 2026-12-15 | as built (#153): the hint bar says how to stop with guided mode off too, opening another project ends the mode, and Option (Alt) with a left drag keeps working as the middle button |
| 0.8.2 | 2026-12-15 | as built (#152): directions of the wheel with Option and Control (C10), one two-finger drag keeps its move through the momentum (C14), Alt after scrolling does not open the menu bar (C15) |
| 0.7.0 | 2026-12-14 | SRC-34 (developer prompt 2026-12-14): scroll and two-finger drag zoom, Option (Alt) orbits, Control pans (C3, C10, C11); Option (Alt) + left drag as the middle button (C12); Navigation page lists the gestures (C13); TC-2 changed, TC-5 and TC-6 added |
| 0.4.3 | 2026-12-14 | as built (#6): where Qt gives no native window to draw into, as under Wayland, the viewport shows the off-screen image (C8); as built (#6): a dragged box takes whole bodies (C6), and what is gone leaves the selection (C8); as built (#6): a model stays framed until the member moves the camera (C9) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.1 | 2026-12-25 | The plane is moved by its arrow or a typed offset (#354); A part reference is not listed as linked; C4 lists the source (#354) |
| 0.21.0 | 2026-12-25 | as built (#69): the two answers to the hint on hidden depths, what counts as a hidden depth, and that the chip of a section opens its panel; a face is found exactly between two of its triangles too (#346, SRC-45); as built (#63): references are listed while their sketch is open; free parts and see-through come with assemblies |
| 0.19.8 | 2026-12-19 | audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution |
| 0.19.5 | 2026-12-19 | as built (#268): the plain-drag hint shows once the project has a step; Option + drag pans also with Shift and while Pan or Orbit is on |
| 0.19.4 | 2026-12-19 | as built (#267): Shift + wheel on macOS pans sideways like a tilt wheel; a tie pans, a zoom follows only the vertical movement, a wheel decides per notch |
| 0.19.0 | 2026-12-19 | New R-VIEW-018: Bring into view on demand, and turn the automatic move off; New R-VIEW-017: Bring a chosen step into view; SRC-42 (#271): choosing a step ends the first framing of the whole model (C9, TC-4), as the view now follows the chosen step (R-VIEW-017) |
| 0.18.0 | 2026-12-19 | SRC-41 (#269): rename in place and in Properties (R-APP-028, R-APP-029, R-SKT-038 C6 TC-2); polygon keeps sides and width (R-SKT-052); fields that say they take typing (R-SKT-053); drag orbits, Option+drag pans, sideways two-finger drag and wheel pan, hint (R-VIEW-002 C3 C10 C12 C13 C16-C18, TC-2 TC-5 TC-6 TC-8 TC-9); Shift+drag box, provisional (R-VIEW-003 C6 TC-3, R-SKT-047 C8 TC-9) |
| 0.14.6 | 2026-12-18 | as built (#242): the grid square is about the nearest crossing, rounded up to whole steps, and fades in four bands; the axis lines fade with it; the tests are named |
| 0.14.2 | 2026-12-18 | as built (#144): TC-5 measures the rim of a cut 8 mm hole and deletes the cut, as HackCAD has no fillet yet; the test is named |
| 0.10.12 | 2026-12-16 | as built (#36): the bottom view has the front at its upper side, dotted outlines and dashed pockets, and no ghosts of an outdated model |
| 0.10.1 | 2026-12-15 | audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8 |
| 0.10.0 | 2026-12-15 | the projection icon is a floor grid, with plainer tooltips (SRC-36, #165) |
| 0.9.2 | 2026-12-15 | as built (#163): tooltips keep off the row and go when what they say is no longer true |
| 0.9.0 | 2026-12-15 | view buttons as one row of icons under the corner widget, with tooltips (SRC-35, #163) |
| 0.8.8 | 2026-12-15 | as built (#154): a drag that begins on a ball of the axis widget rotates too, after 4 px; along the ring only the horizon tilts |
| 0.8.7 | 2026-12-15 | as built (#153): just beside the model, an edge or corner in reach of a pick is what a pan or orbit takes hold of |
| 0.8.5 | 2026-12-15 | as built (#153): the hint bar says how to stop with guided mode off too, opening another project ends the mode, and Option (Alt) with a left drag keeps working as the middle button |
| 0.8.2 | 2026-12-15 | as built (#152): directions of the wheel with Option and Control (C10), one two-finger drag keeps its move through the momentum (C14), Alt after scrolling does not open the menu bar (C15) |
| 0.7.0 | 2026-12-14 | SRC-34 (developer prompt 2026-12-14): scroll and two-finger drag zoom, Option (Alt) orbits, Control pans (C3, C10, C11); Option (Alt) + left drag as the middle button (C12); Navigation page lists the gestures (C13); TC-2 changed, TC-5 and TC-6 added |
| 0.4.3 | 2026-12-14 | as built (#6): where Qt gives no native window to draw into, as under Wayland, the viewport shows the off-screen image (C8); as built (#6): a dragged box takes whole bodies (C6), and what is gone leaves the selection (C8); as built (#6): a model stays framed until the member moves the camera (C9) |
| 0.2.0 | 2026-12-14 | Page created |
