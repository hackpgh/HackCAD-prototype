---
id: SCR-MODEL-12
title: Edge profile
status: active
version: 0.15.10
rev: 2
area: MODEL
maturity: draft
serves: [F-FEAT-9, F-FEAT-8 (E4)]
satisfies: [F-FEAT-9.AC1, F-FEAT-9.AC2, F-FEAT-9.AC3]
source: [SRC-18#p31, SRC-18#p32, SRC-25#p5, SRC-25#p7, SRC-25#p9]
hash: 00eb0f7a6644
pins: [definition@0.10.2, design@0.15.10]
---

E1: Profile | drop-down of the sketches of the part, newest first, "Pick a sketch" while none is chosen | the profile is read in the sketch's own X and Y, whatever plane it lies on.
E2: Edges | the number of picked edges ("8 edges"), with a cross that takes them all away | a click on an edge picks its tangent chain; a click on a picked edge takes its chain out.
E3: Operation | three toggle buttons Cut, Join, New body | Cut by default.
E4: Fit | None, Clearance, Running, Slip, Press, each with what it does ("Slip · Slides in by hand") | the gap makes a cut larger and a join or a new body smaller.
E5: Upside down and Other side | two toggle buttons in the row Turn | turn the profile over or to the other side of the edge.
E6: Inset | value, default 0 | moves the profile away from the edge.
S1: no profile yet: "Pick a profile sketch, or sketch a new one" in the status bar; with a profile and no edge, "Click the edges to run the profile along".
S2: open profile: "This profile is open: close it or use Sweep".
S3: profile too wide for a corner: the corner is red, "Profile too wide for this corner: <the corner's name>" in red in the panel, and OK is off.
I1: entry: Edge profile on the Model toolbar, or the search.
I2: the ghost appears with the first edge and grows with each further edge.
A1: the buttons have names, and every field an accessible name.
