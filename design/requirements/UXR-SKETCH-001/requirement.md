---
id: UXR-SKETCH-001
title: Sketch states never rely on colour
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-3, F-SKT-5, F-SKT-6, F-SKT-10]
applies_to: [SCR-SKETCH-01, SCR-SKETCH-04]
source: [SRC-15#p58, SRC-16#p8, SRC-16#p9]
maturity: draft
hash: 3966d6e7ad38
pins: [definition@0.10.2, design@0.15.11]
---

C1: Every colour state in a sketch MUST carry a second cue: free has open handles, defined has solid handles, conflict has a warning triangle, projected has dashes and a link mark, and a reference overlay has dashes and a REF label.
C2: Violet MUST be used in sketches only for reference overlays; parameter values are purple text, never a line.
C3: Sketch lines MUST keep a contrast of at least 3:1 against the canvas, and labels at least 4.5:1, in the light, dark and high-contrast themes.
V1: A greyscale capture of a sketch holding all five states lets a reader name each one.
