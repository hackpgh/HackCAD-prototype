---
id: R-CAM-028
title: One-page setup sheet
status: active
version: pending
rev: 2
page: REQ.CAM
slot: reqs
order: 28
source: [F-CAM-5.AC6, F-CAM-5.C7, F-CAM-1.C5]
constrained_by: [A-DRW-1, A-CAM-3]
design: [SCR-CAM-04.E1, SCR-CAM-04.E2, SCR-CAM-04.E3, SCR-CAM-04.E4, SCR-CAM-04.E5, SCR-CAM-04.E6, SCR-CAM-04.E7, SCR-CAM-04.S1, SCR-CAM-04.S2]
requires: [R-CAM-026, R-CAM-027, R-CAM-018]
hash: 44028c9d568a
pins: [specification@0.21.4]
refs: [A-DRW-1]
---

C1: A-DRW-1 MUST make a sheet with the project, the machine, the file names, the blank, the zero marked on a picture of the blank, the numbered steps, the flip sentence, the bits with drawer, speed and stick-out, and the run times.
C2: A-DRW-1 MUST state how much free space is needed from zero in +X, -X, +Y, -Y, +Z and -Z, with the note that HackCAD cannot check where the blank sits on the machine.
C3: A-DRW-1 MUST include the safety check: eye and ear protection, clamps clear of the path, emergency stop within reach, another person present for a first run, and for a spindle switched by hand, when to switch it.
C4: A-DRW-1 MUST describe the steps for the file mode that was posted, including when Z is touched off or measured again.
C5: A-DRW-1 MUST mark a sheet for dry-run files with DRY RUN.
C6: A-DRW-1 MUST NOT print a sheet for a job that cannot be posted.
C7: A-DRW-1 MUST fit two setups and eight bits on one Letter or A4 page at a text size of at least 9 pt.
C8: A-DRW-1 MUST number the pages if more are needed.
C9: A-DRW-1 MUST add for a job with an isolation the checks of a circuit board: the blank flat and measured, dust extraction and a mask, and the nets tested with a meter afterwards.
V1: Someone who has not seen the screen can run both sides from the sheet.
