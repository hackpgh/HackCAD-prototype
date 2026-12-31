---
id: SCR-CAM-03
title: Simulation
status: active
version: pending
rev: 3
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-4]
satisfies: [F-CAM-4.AC1, F-CAM-4.AC2, F-CAM-4.AC3, F-CAM-4.AC5, F-CAM-4.AC6]
hash: e6e238aa48b3
pins: [definition@0.12.4]
refs: [DLG-CAM-03]
---

E1: Playback | simulation | One button for Play and Pause, Step to the end of the next tool move, speed 1×, 10×, 50× or Fit to 30 s, and beside them the setup, operation and time that are shown
E2: Scrubber | simulation time | One line under the view for the whole job, divided by operation and setup; findings are marked on it
E3: Run time | estimate | Per setup and in total, such as "31 min + 18 min"
E4: Findings list | simulation | Kind, operation, setup and size, such as "Gouge · 2 Pocket · Setup A · 1.0 mm too deep"
E5: Result line | simulation | "0 warnings. Ready to post." with a check mark, "3 problems. Posting is blocked." with a red triangle, or "0 warnings, but not ready to post" with what is still to do, such as the grip that nobody confirmed
E6: Finished size | simulation and model | For fitted holes and finished faces, the size reached beside the size asked for
E7: What it does not know | simulation | Under "What this simulation does not know", with every result, also a clean one: what was not looked at and what was assumed
E8: Notes | simulation | Under "Good to know": what is no problem but worth reading, such as inside corners that stay round
S1: state not run: no simulation for the current job → the stock uncut, "Not simulated", and Simulate, or the reason why it cannot be simulated yet
S2: state running: checks are being made → progress and Cancel; the result line stays empty until it is complete
S3: state clean: no findings and nothing left to do → E5 with a check mark; nothing of the simulation blocks Post G-code in DLG-CAM-03
S4: state findings: one or more → E4 sorted by time, and posting blocked
S5: state out of date: the job changed → the old picture is greyed with "Changed since this simulation" and Simulate again
I1: entry: Simulate in the toolbar. The panel stands where the job stood, and Close shows the job again and keeps the result
I2: Clicking a finding moves the scrubber to its move, turns the view to it, draws the place in red with hatching, and selects the operation
I3: A cancelled or failed simulation counts as not run
I4: Post G-code above Close opens DLG-CAM-03; when something is in the way, that dialog says what
A1: The scrubber moves with the arrow keys by one second and with Page Up and Page Down by one operation; it reads out the operation and time; Home and End go to the start and the end, and Space plays and pauses
A2: With reduced motion on, playback moves in steps instead of continuously
