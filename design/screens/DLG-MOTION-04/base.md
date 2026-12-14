---
id: DLG-MOTION-04
title: Make links
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-3]
satisfies: [F-MOT-3.AC4]
hash: 449dafe23b4c
pins: [definition@0.2.0]
---

E1: Thickness, Width, Pin diameter | member | 3, 6 and 2 mm
E2: Pin fit | printer profile | Running fit by default
E3: Stack in layers | - | On by default, with a side picture of the layers
E4: Names | linkage | Crank, Coupler and Rocker, editable
S1: state too narrow: the pin hole leaves too little wall → "Width must be at least 4.7 mm for a 2 mm pin"
I1: entry: Make links on a selected linkage sketch
A1: The side picture has a text version, such as "Layer 1 Crank, layer 2 Coupler, layer 3 Rocker"
<!-- file: prose.md -->
Turns the sketch into parts that pass over each other.
