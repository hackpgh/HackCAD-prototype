---
id: UC-SKETCH-11
title: Use a library part's shape for a cutout
status: active
version: 0.17.0
rev: 0
area: SKETCH
hash: e9c415fb3291
maturity: draft
serves: [F-SKT-13]
realizes: [F-SKT-13.UC-1]
satisfies: [F-SKT-13.AC1, F-SKT-13.AC2, F-SKT-13.AC3, F-SKT-13.AC5, F-SKT-13.AC6, F-SKT-13.AC7]
persona: all
screens: [SCR-SKETCH-01, SCR-LIB-01, DLG-SKETCH-05, SCR-SKETCH-02]
flow: FL-SKETCH-03
source: [SRC-44]
pins: [definition@0.12.1, design@0.17.1]
---

G1: Cut a pocket that fits a library part without looking up its dimensions.
P1: A sketch is open on the face that gets the pocket.
T1: The member needs the outline of a nut and opens the library rail.
S1: Search "hex nut", open its details and choose M3 (SCR-LIB-01).
S2: Under Seen from, pick Top for a nut that lies flat, or Side for one that stands on edge.
S3: Click Add to this sketch. The hexagon follows the pointer; click where its centre goes.
S4: Dimension its centre from an edge. In the Polygon section, press Turn to have a flat side on top (SCR-SKETCH-02).
S5: Finish the sketch and cut the shaded region.
X1: S1 — the card is dragged onto the canvas → DLG-SKETCH-05 asks for the side and for copy or reference.
X2: S3 — the shape is only wanted to line up with → Show as reference; it comes in violet dashes with REF.
X3: S2 — the holes of a motor are needed too → tick With inner edges.
X4: S3 — Esc while the shape follows the pointer → nothing is added.
O1: The sketch holds the outline at the part's true size, defined but for its place and angle until the member sets them. The project has no additional part.
