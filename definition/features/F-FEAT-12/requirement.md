---
id: F-FEAT-12
title: "Print features: snap fit, living hinge, diffuser, lip"
status: active
version: 0.11.2
rev: 1
page: FEAT.FEAT
slot: features
order: 12
requires: [F-FEAT-7, F-FEAT-8, F-PRT-1]
source: [SRC-15#p14, SRC-15#p21, SRC-18#p33, SRC-23#p13, SRC-24#p9, SRC-24#p19, SRC-29#p4, SRC-29#p9]
hash: fe874b3407d3
pins: [definition@0.10.2]
refs: [UC-1, UC-2, UC-3]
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
AC4: A hinge strip thinner than the printer's nozzle width is refused, and that width is named, for example 0.4 mm (UC-1).
AC5: Adding a lip and groove to two existing halves gives the same shape as the two-part enclosure would (UC-3).
AC6: A zigzag spring without room for its turns and travel is shown red with the reason and is not added (UC-1).
AC7: Each snap fit, hinge or spring added is one Undo, and its clearance and where it came from are those of the printer profile (UC-1).
N1: If time runs short these are cut except the diffuser, which the flying toaster needs (SRC-29#p9).
