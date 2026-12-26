---
title: "Features: Drawings"
def_version: 0.12.1
status: draft
updated: 2026-12-25
page_id: FEAT.DRW
---

# Features: Drawings

### F-DRW-1 — Drawing sheets and projected views

**Requires:** F-FEAT-1, F-SKT-8

**Problem.** A drawing is how a part leaves the computer for the shop. Made by hand it takes an evening, and it is wrong again after the next change.

**Change.** HackCAD makes the sheet from the model: pick the paper and the projection, and the front, top, right and isometric views are placed, to scale, with hidden edges dashed. Parts worked from both faces, like the router table top, get a top and a bottom view instead. Members add a dimension by clicking an edge. When the model changes, the sheet changes with it; a dimension that lost its edge is marked for a look, never dropped in silence. The title block fills itself in.

**Adding to a sheet (SRC-45).** A new sheet has the views most parts need. Any other side can be added later, and what no dimension can say is written as a note, which may point at an edge. Small pictures in the list show which sheet is which.

**F-DRW-1.UC-1 — Make a drawing for the bench**

**Actor:** a member with a finished part. **Precondition:** the part has at least one solid body.

**Goal:** a true-scale sheet that someone else could build from.

**Outcome:** a sheet with views, dimensions, scale and title block is part of the project.

**F-DRW-1.UC-2 — Change the part after drawing it**

**Actor:** a member who changes a dimension. **Precondition:** a sheet of the part exists.

**Goal:** keep the drawing true without redoing it.

**Outcome:** views and dimensions show the new part; anything that could not follow is pointed out.

### F-DRW-2 — Section views and model dimensions on sheets

**Requires:** F-DRW-1

**Problem.** From above, a slot 3/8 in deep and a hole right through look the same. And the member has already typed every size once, in the sketches.

**Change.** Draw a line across a view and HackCAD cuts the part there and places the section, hatched and labelled. A detail view enlarges a small area. Import model dims brings over the dimensions from the sketches and features and arranges them without overlaps. If a part has depths that no view shows, the app suggests a section.

**F-DRW-2.UC-1 — Show what is inside**

**Actor:** a member with a sheet of a part with pockets. **Precondition:** one outside view is on the sheet.

**Goal:** make depths readable.

**Outcome:** the sheet has a labelled section or detail that follows the model.

**F-DRW-2.UC-2 — Reuse the sizes I already typed**

**Actor:** a member with an undimensioned sheet. **Precondition:** the model has sketch or feature dimensions.

**Goal:** a fully dimensioned sheet without measuring again.

**Outcome:** each model dimension appears once, in the view where it is clearest.

### F-DRW-3 — Hole tables and thread callouts

**Requires:** F-DRW-1, F-FEAT-5

**Problem.** The person at the drill press needs a list: which hole, where, how big, how deep. Written by hand, that list is the part of a drawing most often wrong.

**Change.** HackCAD knows every hole it made. One action places a table with each hole's tag, position, size and depth, and puts the tags beside the holes. Single callouts read like any shop drawing, for example "4X M5×0.8 ↧10" for four tapped holes 10 mm deep, and both follow the model.

**F-DRW-3.UC-1 — Give the shop a hole list**

**Actor:** a member drawing a drilled plate. **Precondition:** the plate's holes were made with the hole tool.

**Goal:** drilling information that is complete and readable.

**Outcome:** a table and tags that match the model's holes, and stay matched.

### F-DRW-4 — GD&T basics and general tolerance block

**Requires:** F-DRW-1, F-MACH-2, F-MACH-4

**Problem.** "Make it flat" and "make it square to that face" mean nothing in the shop without a number and a reference.

**Change.** Every machining sheet states its general tolerance. Members who need more can label faces as datums and add the basic geometric tolerances (flatness, circularity, perpendicularity, parallelism, position and runout) in standard frames. Faces marked as machined show their finish symbol. Nobody is required to use any of this for a simple bracket.

**F-DRW-4.UC-1 — Say how exact the part must be**

**Actor:** a member drawing a machined part. **Precondition:** a sheet with at least one view exists.

**Goal:** a drawing a machinist can quote and make without questions.

**Outcome:** general tolerance, finishes and any geometric tolerances are on the sheet and follow the model.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.1 | 2026-12-25 | AC5 and AC6 measurable from the built sheets (#354); AC4 from the built hole table: positions and lasting tags (#354) |
| 0.12.0 | 2026-12-25 | views added later, notes and pictures of the sheets (#342, #343, #345, SRC-45) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.12.0 | 2026-12-25 | views added later, notes and pictures of the sheets (#342, #343, #345, SRC-45) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.2.0 | 2026-12-14 | Page created |
