---
id: SCR-MODEL-13
title: Revolve, Sweep and Loft
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-1]
satisfies: [F-FEAT-1.AC5, F-FEAT-1.AC6, F-FEAT-1.AC7]
source: [SRC-18#p23, SRC-18#p33, SRC-24#p10, SRC-26#p7]
hash: b461ea9ddeb1
pins: [definition@0.2.0]
---

E1: Profile | picked region | Loft takes two or more, in order, and they can be reordered in a list.
E2: Axis | a sketch line or an edge | Revolve only.
E3: Angle | 360° by default | Revolve only; drag the arrow or type.
E4: Path | connected lines, arcs or splines, or edges | Sweep only.
E5: Profile along the path | Follow the path, or Keep upright | Sweep only.
E6: Follow face | switch with a face picker | Sweep only; keeps the profile on a curved face.
E7: Circle Ø | quick round profile without a sketch | Sweep only.
E8: Guide curves | optional | Loft only.
E9: Operation | New body, Join, Cut, Intersect | as for Extrude.
S1: missing input: the hint bar asks for the next pick ("Now click the axis").
S2: profile crosses the axis: red ghost, "The profile crosses the axis".
S3: path too tight: red at the bend, "The path bends more tightly than the profile allows".
S4: loft profiles twisted: lines between matching points are shown and can be dragged.
I1: entry: R for Revolve outside a sketch; Sweep and Loft on the toolbar or in the search.
A1: the picks are listed in text, so that the order of loft profiles can be changed without the pointer.
<!-- file: prose.md -->
Three tools with one layout: a profile, and what guides it.
