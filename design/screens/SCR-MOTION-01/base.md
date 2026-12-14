---
id: SCR-MOTION-01
title: Motion panel
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-2]
satisfies: [F-MOT-2.AC1, F-MOT-2.AC2, F-MOT-2.AC3, F-MOT-2.AC4, F-MOT-2.AC5]
hash: 476a6493fe84
pins: [definition@0.2.0]
---

E1: Quick tests | joints | Test full travel, One turn of motor, and Press buttons
E2: Play and speed | study | Play, Pause, and 0.25× to 4×
E3: Plot | joint values | Any joint's value over the study, with its lowest, highest and range, such as "swings 43°"
E4: Scrubber | study time | Under the plot and on the same scale; dragging it moves the model
E5: Collision check | member | On by default, with Include reference parts
E6: Results | checks | Collisions with parts and time, then tight clearances such as "Camera is 12 mm from Idler end plate at 500 mm"
E7: Custom | member | Values of each joint over time, for members who want them
E8: Run again | study | Appears when a parameter has changed since the run
S1: state empty: no joint can move → "Nothing can move yet. Add a joint." with Joint
S2: state clean: → "No collisions" with a check mark, and any tight clearances below it
S3: state collision: → playback stopped at the first contact, parts outlined in red with hatching
S4: state out of date: → plot greyed with Run again
S5: state stuck: the mechanism cannot reach the end → "The crank stops at 118°"
I1: entry: Motion in the Assembly toolbar
I2: Clicking a result moves the scrubber to its moment
A1: The scrubber moves with the arrow keys and reads the time and the plotted value
A2: With reduced motion on, Play moves in steps
<!-- file: prose.md -->
One click for the usual tests, with the plot and the model always showing the same moment.
