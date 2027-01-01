---
id: R-ELEC-016
title: Mill this board
status: active
version: pending
rev: 3
page: REQ.ELEC
slot: reqs
order: 16
source: [F-ELEC-2.C8, F-ELEC-2.AC9, F-ELEC-2.AC10, F-ELEC-2.AC11, SRC-16#p26, SRC-19#p25, SRC-21#p14, SRC-31]
requires: [R-ELEC-010]
constrained_by: [A-ELEC-1, A-CAM-1, A-CAM-3, A-UI-1]
design: [SCR-ELEC-02.E17, SCR-ELEC-02.E18, SCR-ELEC-02.S6, SCR-ELEC-02.S9]
hash: 3df4c8d14638
refs: [A-CAM-1, A-CAM-3, A-ELEC-1, A-UI-1, R-ELEC-020]
pins: [specification@0.21.4]
---

C1: A-ELEC-1 MUST hand A-CAM-1 one snapshot of the board: per copper side the copper areas by net, the list of holes with position and diameter, the outline, the thickness, the rules, the bit and depth, and a revision hash of all of these.
C2: A-ELEC-1 MUST give the bottom copper in the board's own coordinates seen from the top, with the side named, so that only A-CAM-1 mirrors it for the flip.
C3: A-ELEC-1 MUST group the holes by diameter, smallest first, including the holes of jumper pads.
C4: A-UI-1 MUST create the milling job with one click: one setup for a single-sided board or two setups with registration pins for a double-sided one, on the project's PCB machine, and open the CAM tab on it.
C5: A-UI-1 MUST ask for one G-code file per side, with the tool changes inside it when the machine profile allows mid-job tool changes, and not split the job by tool itself.
C6: A-UI-1 MUST refuse to create the job while the design check has errors and list them, and ask for confirmation when connections are still open.
C7: A-ELEC-1 MUST draw each gap that A-CAM-1 reports as too narrow for the bit on the board, with the measured gap and the width needed, and remove the mark when a new snapshot no longer has it.
C8: A-ELEC-1 MUST mark the job as out of date as soon as the board's revision hash differs from the job's, and A-CAM-3 refuses to post a job that is out of date.
C9: A-UI-1 MUST offer Update job on a job that is out of date, which sends a new snapshot and keeps the job's own settings.
C10: A-CAM-3 MUST refuse a milling job, and every G-code file, for a board that is linked from a file (R-ELEC-020), because its copper is not known, and name the import of its copper layers as the way to mill it.
V1: The night light gives one setup with 8 holes of 0.9 mm, 30 of 1.0 mm and 2 of 1.2 mm and, on a machine that can change tools during a job, one G-code file; moving a part afterwards marks the job as out of date.
