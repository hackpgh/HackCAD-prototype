---
id: R-APP-912
title: Smooth view with large models
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 912
source: [A-REND-1.K2, F-APP-5, SRC-15#p57]
constrained_by: [A-REND-1]
requires: [R-APP-909]
hash: a0d299f86818
pins: [specification@0.20.9]
---

C1: A-REND-1 MUST draw a 500,000-triangle scene at 1920 × 1080 on the hardware floor with 95% of frames in 16.7 ms or less during a 10 s orbit
C2: A-REND-1 MUST draw at most 500,000 triangles per frame while the camera moves, using lighter meshes for parts that are small on screen
C3: A-REND-1 MUST draw the full-detail meshes again within 500 ms after the camera stops
C4: A-REND-1 MUST use a lighter mesh only where its outline is within 1 pixel of the full mesh on screen
V1: The orbit of a 2,000,000-triangle scene never draws more than 500,000 triangles in a frame, and its still picture matches the full-detail one
<!-- file: TC-1.md -->
---
id: TC-1
title: The triangle limit holds
verifies: [C2]
---

**Given** a scene of 200 instances with 10,000 triangles each, 2,000,000 in all (off-screen renderer test).
**When** the camera orbits once in 120 frames.
**Then** the renderer's counter never exceeds 500,000 triangles in a frame, and every instance is drawn in every frame in which it is in view.
<!-- file: TC-2.md -->
---
id: TC-2
title: Detail comes back and outlines hold
verifies: [C3, C4]
---

**Given** the same scene.
**When** the camera stops, and a picture is taken 500 ms later; and each lighter mesh is drawn alone at the distance where it is first used.
**Then** the still picture equals one drawn with lighter meshes turned off, and each outline differs from the full mesh by at most 1 pixel.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Frame rate on the floor machine
verifies: [C1]
---

**Given** the shop PC with 8 GB of memory and integrated graphics, and the built-in 500,000-triangle test scene in a 1920 × 1080 window.
**When** `HackCAD --measure-orbit` runs for 10 s.
**Then** at least 95% of frames take 16.7 ms or less.
<!-- file: prose.md -->
**Requirement.** Turning, moving and zooming a model of 500,000 triangles runs at 60 frames per second on the hardware floor. For larger models the renderer swaps parts that look small on screen for lighter versions, so that it never draws more than 500,000 triangles while the view is moving. When the view stops, the full detail comes back within half a second. A light version keeps the outline: no edge moves by more than one pixel on screen.

**Rationale.** A view that stutters makes every tool feel broken, and large assemblies are a Must (SRC-15#p57, SRC-15#p62). The sources give the frame rate, the 500,000 triangles and lighter meshes beyond that. The half second, the one-pixel limit and the way of measuring are assumed.

**Verification.** A scripted camera move measures frame times on the floor machine. Automatic tests count drawn triangles and check that detail returns.
