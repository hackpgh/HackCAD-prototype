---
id: DLG-MOTION-03
title: Linkage
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-3]
satisfies: [F-MOT-3.AC1, F-MOT-3.AC2, F-MOT-3.AC3]
hash: 8546461a37bb
pins: [definition@0.2.0]
---

E1: Lengths | member | Crank, Coupler, Rocker and Ground, which accept parameters; ground comes from the two pivots
E2: Check row | calculation | Type, whether the crank turns fully, and the swing, updated at each key press
E3: Suggest | target swing | Angle field, then a proposed rocker length with a ghost and Use this
E4: Turn the crank | - | Handle that moves the sketch through its motion
S1: state works: → check mark and the type
S2: state partial: the crank cannot turn fully → amber, "The crank turns only 140°"
S3: state impossible: → red, with the reason
I1: entry: Linkage in the Motion group while sketching
A1: The Check row is announced half a second after typing stops
<!-- file: prose.md -->
Names what the lengths will do before anything is built.
