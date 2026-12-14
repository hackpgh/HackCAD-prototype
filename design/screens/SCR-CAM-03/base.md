---
id: SCR-CAM-03
title: Simulation
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-4]
satisfies: [F-CAM-4.AC1, F-CAM-4.AC2, F-CAM-4.AC3, F-CAM-4.AC5, F-CAM-4.AC6]
hash: 9324a9a5cf62
pins: [definition@0.2.0]
---

E1: Play, Pause, Step | simulation | Steps move by one tool move; speed 1×, 10×, 50× or Fit to 30 s
E2: Scrubber | simulation time | One line for the whole job, divided by operation and setup; findings are marked on it
E3: Run time | estimate | Per setup and in total, such as "31 min + 18 min"
E4: Findings list | simulation | Kind, operation, setup and size, such as "Gouge · 2 Pocket · Setup A · 1.0 mm too deep"
E5: Result line | simulation | "0 warnings. Ready to post." with a check mark, or "3 problems. Posting is blocked." with a red triangle
E6: Finished size | simulation and model | For fitted holes and finished faces, the size reached beside the size asked for
S1: state not run: no simulation for the current job → the stock uncut, with Simulate
S2: state running: checks are being made → progress and Cancel; the result line stays empty until it is complete
S3: state clean: no findings → E5 with a check mark and Post G-code available
S4: state findings: one or more → E4 sorted by time, and posting blocked
S5: state out of date: the job changed → the old picture is greyed with "Changed since this simulation"
I1: entry: Simulate in the toolbar
I2: Clicking a finding moves the scrubber to its move, turns the view to it, draws the place in red with hatching, and selects the operation
I3: A cancelled simulation counts as not run
A1: The scrubber moves with the arrow keys by one second and with Page Up and Page Down by one operation; it reads out the operation and time
A2: With reduced motion on, playback moves in steps instead of continuously
<!-- file: prose.md -->
The preview for CAM. A member should be able to see the cut, the time and the problems on one screen.
