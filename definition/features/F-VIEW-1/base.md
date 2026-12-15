---
id: F-VIEW-1
title: 3D viewport, view cube, standard views
status: active
version: 0.2.0
rev: 0
page: FEAT.VIEW
slot: features
order: 1
source: [SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13]
requires: [F-APP-1]
hash: e511577f7d69
---

G1: A member can look at the part from any side, point at what they mean, and never lose track of which way is up.
C1: The model is shown in 3D and can be orbited, panned and zoomed smoothly (VW-1). Must.
C2: The view can be perspective or orthographic, and can jump to standard views (VW-1). Must.
C3: What is under the pointer is highlighted, and a click selects it; more can be added to the selection. Must.
C4: Looking from below is labelled as flipped, shows which edge is the front, and shows the top's features faintly (UF-25). Must.
AC1: The view turns to exactly front, top, right, back, bottom, left or isometric in one action (UC-1).
AC2: Pointing at a face, edge or body highlights it before the click, and the click selects the thing that was highlighted (UC-1).
AC3: Choosing the bottom view shows "Bottom (flipped on X)", a front/back marker and faint top features (SRC-20#p13, step 11) (UC-2).
AC4: Orbiting a typical part stays at 60 frames per second on the hardware floor (UC-1).
<!-- file: prose.md -->
**Problem.** Newcomers get lost in 3D: they cannot tell which face they are on, or they cut a recess mirrored because the view was flipped.

**Change.** The model is shown in 3D and turns, slides and zooms smoothly. One action goes to front, top, right, back, bottom, left or isometric, and the view can be perspective or orthographic. Whatever is under the pointer lights up before it is clicked, so members always know what they are about to select. Looking from below is labelled "Bottom (flipped on X)", with a marker for the front and back edges. The features on the top show through as faint ghosts, so a recess lands where it should.

**Done when.** Each standard view is one action away; the highlighted thing is the thing selected; the bottom view carries its label, marker and ghosts; and orbiting a typical part runs at 60 frames per second on the hardware floor.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Look around a part and pick a face
---

**Actor:** Member. **Precondition:** A project with a body is open.

**Goal:** See the part from the needed side and select the right face.

**Outcome:** The wanted face is selected and the view direction is known.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Work on the underside
---

**Actor:** Woodworker adding a recess under a router table top. **Precondition:** The top has features on its upper side.

**Goal:** Place the recess in line with the opening above without mirroring it by mistake.

**Outcome:** The underside is in view, its orientation is clear, and the top's features can be lined up with.
