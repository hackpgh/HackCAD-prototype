---
title: "Features: Viewport and display"
def_version: 0.12.4
status: draft
updated: 2026-12-30
page_id: FEAT.VIEW
---

# Features: Viewport and display

### F-VIEW-1 — 3D viewport, view cube, standard views

**Requires:** F-APP-1

**Problem.** Newcomers get lost in 3D: they cannot tell which face they are on, or they cut a recess mirrored because the view was flipped.

**Change.** The model is shown in 3D and turns, slides and zooms. One action goes to front, top, right, back, bottom, left or isometric, and the view can be perspective or orthographic. Whatever is under the pointer lights up before it is clicked, so members always know what they are about to select. Looking from below is labelled "Bottom (flipped on X)", with a marker for the front and back edges. The features on the top show through as faint ghosts, so a recess lands where it should.

**Done when.** Each standard view is one action away; the highlighted thing is the thing selected; the bottom view carries its label, marker and ghosts; and orbiting a model of 500,000 triangles runs at 60 frames per second on the hardware floor.

**Free rotation and navigation without a middle button (SRC-34).** The standard views and the upright orbit suit most work, but a complex part sometimes has to be turned over like an object in the hand. A free-rotation widget lets the member tilt and turn the model to any orientation, and one action brings back an upright standard view. Scrolling zooms, as members expect from other applications; a modifier key turns scrolling into orbiting or panning, so a trackpad or a mouse without a middle button can do everything a three-button mouse can.

**View controls (SRC-35, SRC-36).** Words on the view controls were large and distracting, so they take little room; but a picture alone does not explain itself to a beginner, so each one says in plain words what it does.

**A grid on the ground (SRC-38).** Without a reference, a newcomer cannot tell whether a sketch is the size of a coin or of a table. A light grid on the ground plane, spaced in the project's units, gives that at a glance. Like the other newcomer aids it is on at first and can be turned off.

**Drag to orbit, sideways to pan (SRC-41).** Testers expected a plain drag on the view to turn it and Option + drag to move it, as in other 3D tools, and a sideways two-finger drag on a trackpad to move the view while up and down zooms. The selection box, which a plain drag drew before, moves to Shift + drag. The developer chose to try this and decide further with testers' feedback, so the box gesture is provisional.

**The chosen step comes to the middle (SRC-42).** Stepping back and forth through a part's history changed the shape under a camera that stayed where it was, so the step a member had just chosen could end up at the edge of the view. Now the view glides to what the chosen step drew or changed: a sketch's curves, the faces a feature made or changed. It keeps the direction the member chose and never comes closer by itself, because a sudden zoom is as disorienting as a part at the edge; it moves back only when the step does not fit, and does not move at all when the step is already near the middle, so that small steps do not make the view twitch. The same move is one key away at any time. Like the other newcomer aids it is on at first and can be turned off.

**F-VIEW-1.UC-1 — Look around a part and pick a face**

**Actor:** Member. **Precondition:** A project with a body is open.

**Goal:** See the part from the needed side and select the right face.

**Outcome:** The wanted face is selected and the view direction is known.

**F-VIEW-1.UC-2 — Work on the underside**

**Actor:** Woodworker adding a recess under a router table top. **Precondition:** The top has features on its upper side.

**Goal:** Place the recess in line with the opening above without mirroring it by mistake.

**Outcome:** The underside is in view, its orientation is clear, and the top's features can be lined up with.

**F-VIEW-1.UC-3 — Inspect a complex part from an odd angle**

**Actor:** Member working on a part with features on many sides, such as an enclosure with bosses inside and clips underneath. **Precondition:** A project with such a body is open.

**Goal:** Look at the part from a direction no standard view gives, tilting or turning it over as if holding it in the hand, then go back to working upright.

**Outcome:** The member has seen the hidden features from the angle they needed, and the view is upright again on a standard view.

**F-VIEW-1.UC-4 — Step through a part's history**

**Actor:** Member checking or changing how a part was built, such as a woodworker going back to the second extrude of a board. **Precondition:** A project with a part of several steps is open, and the member has turned and zoomed the view to their liking.

**Goal:** Go from one step of the part to another and see, each time, what that step drew or changed, without hunting for it in the view or losing the angle they chose.

**Outcome:** What the chosen step drew or changed is in the middle of the view, seen from the same direction, and no part of it is cut off by the edge of the view.

### F-VIEW-2 — Display modes

**Requires:** F-VIEW-1

**Problem.** A shaded model is easy to read but hides what is inside it. A wireframe shows everything but is hard to read. No single look suits every task.

**Change.** The model can be shown shaded, shaded with edges, as a wireframe or as an x-ray. Shaded with edges is the start, each workspace keeps its own mode while the project is open, and the current mode is always visible. Changing it affects only what is on screen, never the model, the selection or an export.

**Done when.** A bearing inside a closed housing can be seen and selected in x-ray; each mode is two actions away; and exports do not depend on the mode.

**F-VIEW-2.UC-1 — See inside without cutting**

**Actor:** Member checking an assembly. **Precondition:** A part is hidden inside another.

**Goal:** See and select the hidden part.

**Outcome:** The part is selected, and the model itself is unchanged.

### F-VIEW-3 — Section view

**Requires:** F-VIEW-1

**Problem.** Wall thickness, lips, sockets and fit gaps are invisible from outside, and members find mistakes there only after printing.

**Change.** The view can be sliced along a plane the member picks, then moves or flips. Cut faces are filled and marked, so solid and empty cannot be confused. The slice exists only on screen: the model, its history and its exports stay whole.

**Done when.** A section through a box with a 2 mm wall shows a filled band 2 mm thick; the view follows the plane as it is dragged; and closing the section restores the whole model with nothing added to the history.

**F-VIEW-3.UC-1 — Check a wall or a fit from inside**

**Actor:** Member about to print an enclosure. **Precondition:** The part is closed or the parts are fitted together.

**Goal:** See the thickness and gaps inside.

**Outcome:** The member has seen the inside at the place that matters, and the model is unchanged.

### F-VIEW-4 — See-through occluders

**Requires:** F-VIEW-2, F-VIEW-5

**Problem.** In an assembly, the part that matters is often behind another one. Hiding parts by hand takes time, and members forget to show them again.

**Change.** When something is selected or moving, the parts in front of it fade: a faint fill in their own colour, with dashed edges. The selection stays solid. This works when modelling, assembling and testing motion, and follows the view as it turns. Clearing the selection restores everything. The app also says when parts are faded, so nobody mistakes a faded part for a missing one.

**Done when.** With the coffee table's lift panel selected, the front apron fades and the mechanism shows behind it; only parts in front are faded; and clearing the selection restores them all.

**F-VIEW-4.UC-1 — Watch a hidden mechanism move**

**Actor:** Member testing a lift-top table. **Precondition:** The moving part is behind an apron.

**Goal:** See the mechanism through the parts in front of it.

**Outcome:** The motion was visible throughout, and no part had to be hidden and shown again.

### F-VIEW-5 — Status block

**Requires:** F-VIEW-1, F-SKT-10

**Problem.** References, unplaced parts and faded parts are easy to forget, and then the view looks wrong for no visible reason.

**Change.** One small block in a fixed corner counts what is special about the view, such as "2 REF · 2 free". Opened, it lists each reference with its source and lets the member show, hide, copy or remove it. It also lists the free parts and says whether parts in front are faded. It closes by itself when the member moves on, remembers its state per member, and takes no space when there is nothing to report.

**Done when.** Two references and two free parts read "2 REF · 2 free"; hiding a reference from the block hides it without removing it; and an ordinary view shows no block.

**F-VIEW-5.UC-1 — Understand what the view is showing**

**Actor:** Member drawing over a reference. **Precondition:** The view contains references or free parts.

**Goal:** Find out what is only a reference and hide one of them.

**Outcome:** The member knows the count and the source of each, and the chosen reference is hidden.

### F-VIEW-6 — Appearance materials

**Requires:** F-VIEW-2, F-PRT-2

**Problem.** Wood species, grain direction and contrast change how furniture looks more than any dimension does, and lumber is expensive to buy twice. A translucent window is also hard to judge as a grey shape.

**Change.** Bodies can be previewed as wood species, metals, translucent plastics and glowing parts. Wood shows its grain along the direction recorded for the part. For printed work, the member can change between materials and print colours, where each body shows its filament's colour. The preview is only a look: it changes no size and no exported shape.

**Done when.** Walnut and maple are clearly different, with grain along each board; an LED glows through a translucent window; the view changes between print colours and materials and back; and no export changes.

**F-VIEW-6.UC-1 — Choose the wood before buying it**

**Actor:** Woodworker. **Precondition:** The table is modelled and its boards have a grain direction.

**Goal:** Compare species and grain, including the contrast of an inlay.

**Outcome:** The member has chosen a combination, and the cut list still holds the recorded grain.

**F-VIEW-6.UC-2 — Preview a lit print**

**Actor:** Member making a toy with LED windows. **Precondition:** The windows are separate translucent bodies.

**Goal:** Judge the glow, then check the filament colours.

**Outcome:** Both looks have been seen without changing the model.

### F-VIEW-7 — Measure

**Requires:** F-VIEW-1

**Problem.** Members constantly need to know how far apart two things are: will this screw reach, is this wall thick enough, does the drawer clear the rail. Without a measuring tool they must add a dimension to a sketch just to read a number, which changes the model.

**Change.** Measure reads a distance, an angle or a radius from whatever the member clicks, in one part or between parts. One click on an edge gives its length, or the diameter and radius if it is round. A second click gives the distance or the angle between the two. For round things, the distance between centres is shown as well as the gap, because either may be the one wanted.

The value is for reading only. Nothing joins the history, nothing needs saving, and exports are unaffected.

**Done when.** The corners of a 40 x 20 x 10 mm box measure 45.83 mm apart, an 8 mm hole shows 8 mm diameter and 4 mm radius, two holes show the distance between their centres, the gap between two parts can be read, and the project is unchanged afterwards.

**F-VIEW-7.UC-1 — Check a size**

**Actor:** Member designing a part. **Precondition:** The project has at least one body or visible sketch.

**Goal:** Know a distance, an angle or a hole size.

**Outcome:** The member has read the value, and the project is unchanged.

**F-VIEW-7.UC-2 — Check the clearance between parts**

**Actor:** Member fitting parts together. **Precondition:** Two parts, or a part and a reference body, are visible.

**Goal:** Know whether there is room between them.

**Outcome:** The member knows the smallest gap and where it is.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.4 | 2026-12-30 | #402 audit: what counts as faded, how it is reported and how a click behaves made measurable as built; #402 audit: default display, per workspace choice and picking hidden items made measurable as built |
| 0.12.1 | 2026-12-25 | AC2 measurable, AC4 from the built section view (#354); AC4 from the built block: opening, closing and the choice kept; requires the references it lists (#354) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.10.1 | 2026-12-19 | definition audit (#278): AC16 as built, a left drag turns the view wherever it starts, not only from empty space (R-VIEW-002 C16) |
| 0.10.0 | 2026-12-19 | SRC-42 (#271, #272): the chosen step comes to the middle of the view, never closer; on demand and can be turned off (C12, C13, AC17-AC19, UC-4) |
| 0.9.0 | 2026-12-19 | SRC-41 (#269): names for parts and sketches (F-APP-6); a polygon keeps its sides as a property and typed fields are plain (F-SKT-2 C6 C7 AC8 AC9); sideways scroll pans, plain drag orbits, Option+drag pans, Shift+drag boxes (F-VIEW-1 C6 C11 AC6 AC16) |
| 0.8.1 | 2026-12-19 | audit (#258): Measure is built (#144); note brought in line |
| 0.6.0 | 2026-12-18 | SRC-38 (#242): a grid on the ground plane in the project's units, on at first, can be turned off (C10, AC15) |
| 0.4.3 | 2026-12-15 | AC13 measures the buttons for the view, not the cube or the axis widget (#168) |
| 0.4.2 | 2026-12-15 | audit (#168): F-VIEW-1 names no control: C8 and AC9-AC12 retired for C9, AC13, AC14 (little room, says what each does) |
| 0.4.1 | 2026-12-15 | audit (#168): F-VIEW-1 cites SRC-35 and SRC-36, gains the icon row (C8, AC9-AC12) as built; smoothness and typical part replaced by 60 fps at 500,000 triangles; F-APP-5 AC5 gets the 1280 x 800 window; F-HIST-5 C2 and C4 get 150 ms and 1 second |
| 0.4.0 | 2026-12-14 | SRC-34 (developer prompt 2026-12-14): free rotation to any orientation (C5, AC5, AC8, UC-3), scroll zooms with modifiers to orbit and pan (C6, AC6), navigation without a middle button (C7, AC7) |
| 0.3.2 | 2026-12-14 | original wording restored: the audit's measure could not be met by an ordinary image, or was weaker than the intent (#146) |
| 0.3.1 | 2026-12-14 | Measurable acceptance criteria for F-TYPE-2 AC3, F-VIEW-6 AC1, F-CAM-7 AC1; F-FEAT-1 requires F-SKT-1 (audit, #146); Prose of F-VIEW-6 and F-CAM-7 follows the measurable AC1 (audit, #146) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.12.1 | 2026-12-25 | AC2 measurable, AC4 from the built section view (#354); AC4 from the built block: opening, closing and the choice kept; requires the references it lists (#354) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.10.1 | 2026-12-19 | definition audit (#278): AC16 as built, a left drag turns the view wherever it starts, not only from empty space (R-VIEW-002 C16) |
| 0.10.0 | 2026-12-19 | SRC-42 (#271, #272): the chosen step comes to the middle of the view, never closer; on demand and can be turned off (C12, C13, AC17-AC19, UC-4) |
| 0.9.0 | 2026-12-19 | SRC-41 (#269): names for parts and sketches (F-APP-6); a polygon keeps its sides as a property and typed fields are plain (F-SKT-2 C6 C7 AC8 AC9); sideways scroll pans, plain drag orbits, Option+drag pans, Shift+drag boxes (F-VIEW-1 C6 C11 AC6 AC16) |
| 0.8.1 | 2026-12-19 | audit (#258): Measure is built (#144); note brought in line |
| 0.6.0 | 2026-12-18 | SRC-38 (#242): a grid on the ground plane in the project's units, on at first, can be turned off (C10, AC15) |
| 0.4.3 | 2026-12-15 | AC13 measures the buttons for the view, not the cube or the axis widget (#168) |
| 0.4.2 | 2026-12-15 | audit (#168): F-VIEW-1 names no control: C8 and AC9-AC12 retired for C9, AC13, AC14 (little room, says what each does) |
| 0.4.1 | 2026-12-15 | audit (#168): F-VIEW-1 cites SRC-35 and SRC-36, gains the icon row (C8, AC9-AC12) as built; smoothness and typical part replaced by 60 fps at 500,000 triangles; F-APP-5 AC5 gets the 1280 x 800 window; F-HIST-5 C2 and C4 get 150 ms and 1 second |
| 0.4.0 | 2026-12-14 | SRC-34 (developer prompt 2026-12-14): free rotation to any orientation (C5, AC5, AC8, UC-3), scroll zooms with modifiers to orbit and pan (C6, AC6), navigation without a middle button (C7, AC7) |
| 0.3.2 | 2026-12-14 | original wording restored: the audit's measure could not be met by an ordinary image, or was weaker than the intent (#146) |
| 0.3.1 | 2026-12-14 | Measurable acceptance criteria for F-TYPE-2 AC3, F-VIEW-6 AC1, F-CAM-7 AC1; F-FEAT-1 requires F-SKT-1 (audit, #146); Prose of F-VIEW-6 and F-CAM-7 follows the measurable AC1 (audit, #146) |
| 0.2.0 | 2026-12-14 | Page created |
