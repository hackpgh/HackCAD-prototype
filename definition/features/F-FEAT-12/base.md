---
id: F-FEAT-12
title: "Print features: snap fit, living hinge, diffuser, lip"
status: active
version: 0.2.0
rev: 0
page: FEAT.FEAT
slot: features
order: 12
requires: [F-FEAT-7, F-FEAT-8]
source: [SRC-15#p14, SRC-15#p21, SRC-18#p33, SRC-23#p13, SRC-24#p9, SRC-24#p19, SRC-29#p4, SRC-29#p9]
hash: f4f0f6b9c0b0
pins: [definition@0.10.2]
---

G1: A member adds the small printed mechanisms that plastic parts need, without modelling them by hand.
C1: A snap fit joins two bodies: a hook on one and a catch on the other (Should, MX-7).
C2: A living hinge joins two bodies with a thin strip that bends (Should, MX-7).
C3: A print-in-place zigzag spring connects two bodies with a chosen travel (Should, SRC-24#p9).
C4: A light diffuser closes an opening with a thin translucent body (Should, MX-7).
C5: A lip and groove can be added to a shell that is already split (Should, MX-7).
C6: Gaps and thinnest sections come from the printer.
AC1: The toaster's lever gets a zigzag spring with 4 turns, 30 mm of travel and 0.4 mm clearance, in one piece with the liner (UC-1) (SRC-24#p9, step 8).
AC2: A diffuser 1.2 mm thick with an inset of 0.2 mm all round fills the oval window as its own translucent body (UC-2) (SRC-24#p19, step 18).
AC3: A lid with a snap fit and the box it closes have matching hook and catch, with the printer's clearance between them (UC-1) (SRC-23#p13, step 12).
AC4: A hinge thinner than the printer can make is refused, and the smallest thickness is named (UC-1).
AC5: Adding a lip and groove to two existing halves gives the same shape as the two-part enclosure would (UC-3).
N1: If time runs short these are cut except the diffuser, which the flying toaster needs (SRC-29#p9).
<!-- file: prose.md -->
**Problem.** Clips, hinges, springs and light windows decide whether a printed case is pleasant to use. Their sizes depend on the printer, and members copy them from the web and hope.

**Change.** Snap fits, living hinges and zigzag springs are ready-made steps that take two bodies and a few plain values, with gaps and thin sections from the printer's profile. A diffuser closes an opening with a thin translucent body. A lip can be added to halves that were split earlier.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Add a clip, hinge or spring between two bodies
---

**Actor:** a member designing a printed case or toy.

**Precondition:** two bodies that should clip, bend or spring back.

**Goal:** a working printed mechanism without metal parts.

**Outcome:** both bodies have matching geometry sized for the printer.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Close a window with a diffuser
---

**Actor:** a member putting LEDs behind a window.

**Precondition:** an opening in a body.

**Goal:** a thin window that spreads the light.

**Outcome:** a separate translucent body sits in the opening with a press-fit gap.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Add a lip to halves that are already split
---

**Actor:** a member whose case halves do not line up.

**Precondition:** two bodies that meet on one plane.

**Goal:** make the halves locate on each other.

**Outcome:** one half has a lip and the other a matching groove.
