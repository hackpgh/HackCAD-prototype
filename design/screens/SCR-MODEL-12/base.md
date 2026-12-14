---
id: SCR-MODEL-12
title: Edge profile
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-9, F-FEAT-8 (E4)]
satisfies: [F-FEAT-9.AC1, F-FEAT-9.AC2, F-FEAT-9.AC3]
source: [SRC-18#p31, SRC-18#p32, SRC-25#p5, SRC-25#p7, SRC-25#p9]
hash: 892dc742d079
pins: [definition@0.2.0]
---

E1: Profile | a sketch, or one of the recent profiles with a picture | "Sketch a new one" opens a sketch across the first edge.
E2: Edges | picked edges | a tangent chain is picked together.
E3: Operation | Cut, Join, New body | Cut by default.
E4: Fit | None, Clearance, Running, Slip, Press | for shapes that must match another.
E5: Upside down and Other side | two buttons | turn the profile over or to the other side of the edge.
E6: Inset | value, default 0 | moves the profile away from the edge.
S1: no profile yet: "Pick a profile sketch, or sketch a new one".
S2: open profile: "This profile is open: close it or use Sweep".
S3: profile too wide for a corner: the corner is red, "Profile too wide for this corner".
I1: entry: Edge profile on the Model toolbar, or the search.
I2: the ghost appears with the first edge and grows with each further edge.
A1: the buttons have names as well as pictures.
<!-- file: prose.md -->
Pick a profile, pick the edges. The path and the corners are worked out by the tool.
