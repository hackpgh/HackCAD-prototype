---
id: F-FEAT-9
title: Edge profile
status: active
version: 0.2.0
rev: 0
page: FEAT.FEAT
slot: features
order: 9
requires: [F-FEAT-1, F-FEAT-8]
source: [SRC-15#p21, SRC-15#p22, SRC-15#p29, SRC-18#p31, SRC-18#p32, SRC-25#p5, SRC-25#p7, SRC-25#p9]
hash: e0c3e6da8116
pins: [definition@0.8.0]
---

G1: A member runs one drawn profile around any edges, without setting up a sweep path.
C1: Any sketched profile can be swept along picked edges as a cut, a join or a new body (Must, UF-67).
C2: Corners between the picked edges are completed cleanly.
C3: The same profile can be used again elsewhere, with a fit, so that matching shapes always match (TU-5).
AC1: One stepped profile 4.65 mm tall, with two 45° slopes, swept around the 42 mm cell as a cut gives the same slope on all four sides and round the corners (UC-1) (SRC-25#p5, step 4).
AC2: The same profile as a new body with a clearance fit gives the foot that drops into the cell (UC-1) (SRC-25#p7, step 6).
AC3: The same profile upside down, joined to the top edge, gives the stacking lip (UC-1) (SRC-25#p9, step 8).
AC4: Changing the profile once changes the cell, the foot and the lip (UC-1).
<!-- file: prose.md -->
**Problem.** Sketching a profile on a plane through an edge and then sweeping it uses two tools and two ideas that are new to most members.

**Change.** The member draws a profile once, picks the edges, and HackCAD runs it around them as a cut, a join or a new body. The same profile can be used again with a fit, which is how a Gridfinity base, foot and lip always match. Roundovers and ogees on furniture work the same way.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Run a profile around edges
---

**Actor:** a member making a stacking lip, a base or a roundover.

**Precondition:** a profile is sketched and a body has edges.

**Goal:** the same shape along every picked edge.

**Outcome:** the edges carry the profile, and follow when it is redrawn.
