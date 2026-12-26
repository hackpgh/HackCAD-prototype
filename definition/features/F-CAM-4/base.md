---
id: F-CAM-4
title: Toolpath and stock simulation
status: active
version: 0.2.0
rev: 0
page: FEAT.CAM
slot: features
order: 4
source: [SRC-15#p26, SRC-15#p34, SRC-15#p54, SRC-15#p56, SRC-16#p25, SRC-20#p23, SRC-22#p14, SRC-22#p15]
requires: [F-CAM-2]
hash: 2515e9ce719c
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
AC4: The as-cast side plate in soft jaws on its rib side is reported to have enough contact (SRC-22#p14, step 12) (UC-3).
AC5: After any change to the job, the earlier result no longer counts as a pass (UC-2).
AC6: Every one of the six kinds of finding is raised by a job made to contain it, and none is raised by the corrected job (UC-2).
<!-- file: prose.md -->
**Problem.** A gouge, a rapid move through stock or a clamp in the way can break a bit, ruin the work or hurt someone. Members have no practical way to see these in G-code.

**Change.** The simulation is the preview for CAM. It removes stock from the real blank, lists what is wrong in plain words, and takes the member to the move that causes it.

**What it covers.**

- The whole job plays back as stock being removed, per operation and per setup, with a scrubber (CM-7, Must).
- The simulation finds gouges into the part, uncut material, rapid moves through stock, a tool that is too short, contact with workholding, and moves outside the machine's travel (CM-7, Must).
- Each finding leads to the exact move and its operation (SRC-16#p25, Must).
- A run time is estimated for every setup (CM-7, Must).
- Workholding is checked on the blank's real shape, with a warning for small contact, thin faces and rough faces (UF-43, Should).

**Done when.**

- The router table top simulates both setups with 0 warnings and shows a run time for each (SRC-20#p23, step 21) (UC-1).
- A job edited to cut 1 mm too deep reports a gouge, and selecting the finding shows the move and its operation (UC-2).
- Simulation plays at 60 frames a second on the minimum hardware (SRC-15#p56) (UC-1).
- The as-cast side plate in soft jaws on its rib side is reported to have enough contact (SRC-22#p14, step 12) (UC-3).
- After any change to the job, the earlier result no longer counts as a pass (UC-2).
- Every one of the six kinds of finding is raised by a job made to contain it, and none is raised by the corrected job (UC-2).
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Watch the job before running it
---

**Actor:** Member with operations ready.

**Precondition:** Every operation has a toolpath.

**Goal:** See what the machine will do and how long it takes.

**Outcome:** The member has watched the cut, seen the run time, and has a clean result.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Find and fix a problem
---

**Actor:** Member whose simulation shows a finding.

**Precondition:** The simulation has at least one finding.

**Goal:** Understand and correct the cause.

**Outcome:** The finding is gone after the fix and a new simulation.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Check the grip on an odd-shaped blank
---

**Actor:** Member holding a casting in a vise.

**Precondition:** Workholding and the gripped face are chosen.

**Goal:** Know whether the blank is held well enough.

**Outcome:** Contact is confirmed, or a warning says which face is thin or rough.
