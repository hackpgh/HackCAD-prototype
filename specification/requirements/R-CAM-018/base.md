---
id: R-CAM-018
title: Flip animation and flip wording
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 18
source: [F-CAM-1.AC4, F-CAM-1.C5]
constrained_by: [A-UI-1, A-REND-1, A-CAM-1]
design: [DLG-CAM-02.E2, DLG-CAM-02.E4, DLG-CAM-02.E5, DLG-CAM-02.A1, SCR-CAM-04.E4]
requires: [R-CAM-017]
hash: 18d29700b4b6
pins: [specification@0.21.4]
---

C1: A-REND-1 MUST show the blank turning about the chosen axis in 1 to 2 s with its front edge marked.
C2: A-REND-1 MUST repeat the animation on request.
C3: A-UI-1 MUST show three still pictures instead when the system asks for reduced motion.
C4: A-CAM-1 MUST produce the flip's sentence from the axis: X, "Turn the blank over so that the front edge goes to the back."; Y, "Turn the blank over so that the left edge goes to the right.".
C5: A-UI-1 MUST show the same sentence in the panel and on the setup sheet, and the result of the pin check beside it.
V1: The words, the animation and the second setup's coordinates describe the same turn.
<!-- file: TC-1.md -->
---
id: TC-1
title: Flip on X
verifies: [C1, C2, C4, C5]
---

**Runner.** Qt Test (shell)

**Given** the router table job.

**When** a setup is added with On X axis, and then the setup sheet is opened.

**Then** an animation of 1 to 2 s ends with the front edge at the back, the panel and the sheet hold the same sentence, and the panel reads "Pin holes line up".
<!-- file: TC-2.md -->
---
id: TC-2
title: Flip on Y
verifies: [C4]
---

**Runner.** GoogleTest (core)

**Given** a job flipped on Y.

**When** the sentence is requested.

**Then** it is the left-to-right sentence, and the point at the left edge of setup A is at the right edge of setup B.
<!-- file: TC-3.md -->
---
id: TC-3
title: Reduced motion
verifies: [C3]
---

**Runner.** Qt Test (shell)

**Given** reduced motion is on in the system.

**When** a flipped setup is added.

**Then** three still pictures are shown, and no frame changes by itself.
<!-- file: prose.md -->
**Requirement.** The member sees the blank turn over, reads in words which edge goes where, and finds the same words on the printed sheet.

- The viewport must show the blank turning about the chosen axis in 1 to 2 s with its front edge marked, and must repeat the animation on request.
- The app window must show three still pictures instead when the system asks for reduced motion.
- The toolpath engine must produce the flip's sentence from the axis: X, "Turn the blank over so that the front edge goes to the back."; Y, "Turn the blank over so that the left edge goes to the right."
- The app window must show the same sentence in the panel and on the setup sheet, and the result of the pin check beside it.

**Rationale.** A two-sided job most often fails at the machine because the blank was turned the wrong way (SRC-20#p26). One sentence from one source cannot contradict itself.

**Verification.** Qt Test reads the sentences and compares the animation's last picture with setup B. The words, the animation and the second setup's coordinates describe the same turn.
