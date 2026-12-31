---
id: R-CAM-021
title: Simulation playback and run time
status: active
version: pending
rev: 1
page: REQ.CAM
slot: reqs
order: 21
source: [F-CAM-4.AC1, F-CAM-4.AC3, F-CAM-4.C1, F-CAM-4.C4]
constrained_by: [A-CAM-2, A-REND-1]
design: [SCR-CAM-03.E1, SCR-CAM-03.E2, SCR-CAM-03.E3, SCR-CAM-03.A1, SCR-CAM-03.A2, SCR-CAM-03.S1, SCR-CAM-03.S2]
requires: [R-CAM-020]
hash: 01b80f0875b7
pins: [specification@0.21.4]
refs: [A-CAM-2, A-REND-1, A-UI-1]
---

C1: A-REND-1 MUST play the stock removal of the router table job at 60 frames a second on the minimum hardware.
C2: A-CAM-2 MUST show the state at any scrubber position within 100 ms, equal to the state reached by playing up to it.
C3: A-CAM-2 MUST estimate each setup's run time from the feeds, the rapid speed, acceleration, spindle starts and 30 s for each bit change, within 10% of an independent calculation that follows the same moves in small steps of time.
C4: A-UI-1 MUST offer play, pause, single steps and the speeds 1x, 10x, 50x and fit to 30 s.
C5: A-UI-1 MUST move in steps when the system asks for reduced motion.
C6: A-CAM-2 MUST start setup B from the stock that setup A left, turned over.
V1: Both setups of the router table play one after the other and show two run times.
