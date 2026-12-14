---
id: UXR-MOTION-002
title: Playback and plots stay usable without animation or colour
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
serves: [F-MOT-2]
applies_to: [SCR-MOTION-01, SCR-CAM-03]
source: [SRC-16#p35, SRC-16#p8]
hash: 2e249a6b745a
pins: [definition@0.3.0, design@0.4.8]
---

C1: With the system's reduce-motion setting on, playback MUST move in steps, and nothing MUST start to move on its own.
C2: Several plotted lines MUST differ in line style as well as colour, and each MUST be labelled at its end.
V1: Turn on reduced motion and play a study; print a plot with three lines in black and white and tell them apart.
