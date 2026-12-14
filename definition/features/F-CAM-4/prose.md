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
