---
id: SCR-MOTION-01
title: Motion panel
status: active
version: pending
rev: 2
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-2]
satisfies: [F-MOT-2.AC1, F-MOT-2.AC2, F-MOT-2.AC3, F-MOT-2.AC4, F-MOT-2.AC5]
hash: 08be44d76598
pins: [definition@0.12.4]
---

E1: Quick tests | joints | Test full travel, One turn of motor, Press buttons and Custom; a click adds the study to the project and runs it at once
E2: Play and speed | study | Play, Pause, and 0.25× to 4×
E3: Plot | joint values | Up to six joints, picked in the menu Plot, each with its lowest, highest and range, such as "swings 43°"; the curves carry the names of their joints at the end, and the one from before a change is dashed; in a window too low for curves the ranges stay
E4: Scrubber | study time | Under the plot and on the same scale; dragging it moves the model
E5: Collision check | member | On by default, with Include reference parts
E6: Results | checks | Collisions with parts and time, then tight clearances such as "Camera is 12 mm from Idler end plate at 500 mm", what overlaps before anything moves, what was not checked and why; for Press buttons a line for each switch
E7: Custom | member | Of a study made with Custom: a table with the values of each joint over time, where times and joints can be added
E8: Run again | study | Appears when a parameter, a joint or a part has changed since the run
E9: Studies | project | The studies that are kept with the project, to choose one; a cross deletes the chosen one
S1: state empty: no joint can move → "Nothing can move yet. Add a joint." with Joint
S2: state clean: → "No collisions" with a check mark, and any tight clearances below it
S3: state collision: → playback stopped at the first contact, parts outlined in red with hatching; Show all collisions goes on to the end of the movement
S4: state out of date: → plot greyed with Run again and a line that says so; the scrubber moves the plot's cursor and no longer the model
S5: state stuck: the mechanism cannot reach the end → "The crank stops at 118°"
S6: state running: → a line says that it works and that Esc stops it; what was not looked at reads "not checked"
I1: entry: Motion in the Assembly toolbar
I2: Clicking a result moves the scrubber to its moment
I3: While the study stands at its start, a part can be dragged by hand, and what is linked goes with it; that is one step to undo
A1: The scrubber moves with the arrow keys and reads the time and the plotted value; Space plays and pauses, Esc closes the panel
A2: With reduced motion on, Play moves in steps, one each second
