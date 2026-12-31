---
id: R-CAM-021
title: Simulation playback and run time
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 21
source: [F-CAM-4.AC1, F-CAM-4.AC3, F-CAM-4.C1, F-CAM-4.C4]
constrained_by: [A-CAM-2, A-REND-1]
design: [SCR-CAM-03.E1, SCR-CAM-03.E2, SCR-CAM-03.E3, SCR-CAM-03.A1, SCR-CAM-03.A2, SCR-CAM-03.S1, SCR-CAM-03.S2]
requires: [R-CAM-020]
hash: 22ec2d163684
pins: [specification@0.21.4]
---

C1: A-REND-1 MUST play the stock removal of the router table job at 60 frames a second on the minimum hardware.
C2: A-CAM-2 MUST show the state at any scrubber position within 100 ms, equal to the state reached by playing up to it.
C3: A-CAM-2 MUST estimate each setup's run time from the feeds, the rapid speed, acceleration, spindle starts and 30 s for each bit change, within 10% of the reference simulator.
C4: A-UI-1 MUST offer play, pause, single steps and the speeds 1x, 10x, 50x and fit to 30 s.
C5: A-UI-1 MUST move in steps when the system asks for reduced motion.
C6: A-CAM-2 MUST start setup B from the stock that setup A left, turned over.
V1: Both setups of the router table play one after the other and show two run times.
<!-- file: TC-1.md -->
---
id: TC-1
title: Frame rate
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** the router table job on the CI reference machine at 50x.

**When** it plays for 30 s.

**Then** at least 95% of the frames take 16.7 ms or less.
<!-- file: TC-2.md -->
---
id: TC-2
title: Any moment
verifies: [C2, C6]
---

**Runner.** GoogleTest (core)

**Given** the two-setup job.

**When** the scrubber is moved to 70%, and then the job is played from the start to 70%.

**Then** the height fields are equal, each within 100 ms, and at the start of setup B the pockets of setup A are on the underside.
<!-- file: TC-3.md -->
---
id: TC-3
title: Run time
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** a job with 1000 mm of cutting at 1000 mm/min, 500 mm of rapids at 5000 mm/min and one bit change.

**When** the time is estimated.

**Then** it is within 10% of the reference simulator, and the value includes 30 s for the change.
<!-- file: TC-4.md -->
---
id: TC-4
title: Controls
verifies: [C4, C5]
---

**Runner.** Qt Test (shell)

**Given** a simulated job with reduced motion on.

**When** Play is pressed, and the arrow keys and Page Down are used on the scrubber.

**Then** playback moves in steps, an arrow moves by 1 s, and Page Down goes to the next operation.
<!-- file: prose.md -->
**Requirement.** The member watches the stock being removed, can go to any moment, and sees how long each setup takes.

- The viewport must play the stock removal of the router table job at 60 frames a second on the minimum hardware.
- The simulation must show the state at any scrubber position within 100 ms, equal to the state reached by playing up to it.
- The simulation must estimate each setup's run time from the feeds, the rapid speed, acceleration, spindle starts and 30 s for each bit change, within 10% of the reference simulator.
- The app window must offer play, pause, single steps and the speeds 1x, 10x, 50x and fit to 30 s, and must move in steps when the system asks for reduced motion.
- The simulation must start setup B from the stock that setup A left, turned over.

**Rationale.** The simulation is the preview for CAM (SRC-20#p23). The 60 frames a second are from SRC-15#p56. The 10%, the 100 ms and the 30 s are assumed.

**Verification.** A performance test in CI, GoogleTest for the time and the states, and Qt Test for the controls. Both setups of the router table play one after the other and show two run times.
