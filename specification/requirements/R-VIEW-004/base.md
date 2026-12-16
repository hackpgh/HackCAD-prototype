---
id: R-VIEW-004
title: Labelled bottom view
status: active
version: 0.2.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 4
source: [F-VIEW-1.AC3, F-VIEW-1.C4, SRC-15#p25, SRC-20#p13, SRC-16#p31]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-06.E4, SCR-SHELL-06.E5, SCR-SHELL-06.S1]
requires: [R-VIEW-002]
hash: 128e46346991
pins: [specification@0.10.1]
---

C1: A-UI-1 MUST show the label "Bottom (flipped on X)" while the view looks along the model's up direction from below, within 1°.
C2: A-REND-1 MUST turn the bottom view as a flip about the X axis, so that left and right stay the same as in the top view and front and back change places.
C3: A-UI-1 MUST show "FRONT" and "BACK" at the matching edges of the model in that view.
C4: A-REND-1 MUST draw the outlines of features on the top side as faint ghosts, and hidden pockets as dashed lines, in that view.
C5: A-UI-1 MUST let a sketch in that view snap to the ghosted outlines' centres and points only through projected geometry.
C6: A-UI-1 MUST remove the label, marker and ghosts as soon as the view leaves the bottom.
V1: A hole near the left front corner of the part is at the upper left of the screen in the bottom view.
<!-- file: TC-1.md -->
---
id: TC-1
title: Label, marker and direction
verifies: [C1, C2, C3, C6]
---

Qt Test, shell (SRC-20#p13, step 11).

**Given** a 20 × 14 in plate with a 1 in hole 2 in from the left edge and 2 in from the front edge.
**When** the bottom face of the view cube is clicked, and then the view is orbited by 5°.
**Then** the label reads "Bottom (flipped on X)"; the hole is on the left half and the upper half of the screen; "FRONT" is at the upper edge and "BACK" at the lower one; and after the orbit all three are gone.
<!-- file: TC-2.md -->
---
id: TC-2
title: Ghosts
verifies: [C4, C5]
---

Qt Test, shell.

**Given** the plate with a through hole and a 3/8 in deep slot from the top.
**When** the bottom view is opened, a sketch is started on the bottom face, and the pointer goes to the ghosted slot's corner; then the hole's edge is projected.
**Then** the slot shows as dashed lines, the pointer does not snap to it, and the projected circle's centre can be snapped to.
<!-- file: prose.md -->
**Requirement.** Looking from below shows the label "Bottom (flipped on X)". The part is turned over about its X axis: left stays left, and front and back change places. "FRONT" and "BACK" mark the matching edges. The outlines of features on the top show as faint ghosts and hidden pockets as dashed lines, so something underneath can be lined up with them. The ghosts are only for looking; a sketch lines up with them by projecting the wanted edge. All of it disappears when the view turns away.

**Rationale.** Recessing the underside of the router table (SRC-20#p13, step 11) is where members mirrored their work by mistake (UF-25).

**Verification.** Qt Test on the router table top.
