---
id: F-CAM-4
title: Toolpath and stock simulation
status: active
version: 0.12.1
rev: 1
page: FEAT.CAM
slot: features
order: 4
source: [SRC-15#p26, SRC-15#p34, SRC-15#p54, SRC-15#p56, SRC-16#p25, SRC-20#p23, SRC-22#p14, SRC-22#p15]
requires: [F-CAM-2]
hash: e359556fc5f7
refs: [UC-1, UC-2, UC-3]
---

G1: Problems show up on the screen, not on the machine.
C1: The whole job plays back as stock being removed, per operation and per setup, with a scrubber (CM-7, Must).
C2: The simulation finds gouges into the part, uncut material, rapid moves through stock, a tool that is too short, contact with workholding, and moves outside the machine's travel (CM-7, Must).
C3: Each finding leads to the exact move and its operation (SRC-16#p25, Must).
C4: A run time is estimated for every setup (CM-7, Must).
C5: Workholding is checked on the blank's real shape, with a warning for small contact, thin faces and rough faces (UF-43, Should).
AC1: The router table top simulates both setups with 0 warnings and shows a run time for each (SRC-20#p23, step 21) (UC-1).
AC2: A job edited to cut 1 mm too deep reports a gouge, and selecting the finding shows the move and its operation (UC-2).
AC3: Simulation plays at 60 frames a second on the minimum hardware (SRC-15#p56) (UC-1).
AC4: The as-cast side plate in soft jaws on its rib side gets no workholding warning: the contact is at least 50% of the jaw area and the gripped wall is at least 6 mm thick (SRC-22#p14, step 12) (UC-3).
AC5: After any change to the job, the earlier result no longer counts as a pass (UC-2).
AC6: Every one of the six kinds of finding is raised by a job made to contain it, and none is raised by the corrected job (UC-2).
